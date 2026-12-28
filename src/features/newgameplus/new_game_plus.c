/*
 * New Game+: what a finished game hands to the next one, and the enemies it meets there
 * (docs/new-game-plus.md, decision 0061). The hooks in the game's code are marked skies:.
 */
#include "new_game_plus.h"
#include "new_game_plus_scale.h"

#include <string.h>

#include "../../game/include/battle_data.h"
#include "../../game/include/game_progress.h"
#include "../../game/include/growth_tables.h"
#include "platform.h"

#define MODULE "skies::ngplus"

extern unsigned int event_flag_bits[];
extern GrowthTables *growth_tables;
extern unsigned char character_records[]; /* 0x98 bytes a character: what each starts with */
extern void party_refresh_summary(void);
extern void inventory_take_category0(int value);
extern void inventory_take_category1(int value);
extern void inventory_take_category2(int value);
extern void skies_save_state_notice_for(const char *text, float seconds);

enum {
    CHARACTERS = 6,
    SLOTS = 7,                  /* the load screen's rows (card_menu.h, slots_20) */
    IMAGE_PROGRESS = 0x10,      /* game_progress in a save's image (memory_card.c) */
    IMAGE_FLAGS = 0x2370,       /* event_flag_bits in it */
    IMAGE_TAG = 0x2340,         /* retail leaves +0x1700 to +0x236F zero; the port's other
                                   tags are at +0x1700, +0x1720 and +0x2360 */
    FLAG_SOLTIS = 0x232,        /* set on arriving in Soltis: the story's last stretch, and the
                                   last place that has a save point */
    FLAG_HAS_BEEN = 0x402,      /* + character: has been in the party */
    FLAG_IN_PARTY = 0x408,      /* + character: is in it */
    CUPIL_LINKS = 0x40,         /* of value_B50: Fina's Cupil is at two links */
    CHAMS_MOST = 60,            /* how many Chams there are, so none is counted twice */
    STAT_MOST = 9999,
    HP_MOST = 9999999           /* an enemy with this much isn't meant to be beaten */
};

static const char TAG[4] = {'N', 'G', 'P', '1'};

static int offered;
/* The title's own, never alive in a game a save state can be made of. */
static int picking;
static int slot_refused[SLOTS];
static int taken;
static int taken_cycle;
static int taken_members;
static GameProgress taken_progress;

#include "../savestate/kept_begin.h"
static int cycle;   /* how many finished games this one follows; 0 in a plain game */
static int members; /* a bit per character who carries over */
#include "../savestate/kept_end.h"

void skies_new_game_plus_enable(int on) { offered = on != 0; }

int skies_new_game_plus_offered(void) { return offered; }

static int flag_in(const unsigned char *image, int flag) {
    unsigned int word;

    memcpy(&word, image + IMAGE_FLAGS + (flag >> 5) * 4, sizeof(word));
    return (word >> (flag & 31)) & 1;
}

/* --- the title and the load screen --- */

void skies_new_game_plus_pick(int on) {
    picking = on;
    taken = 0;
    memset(slot_refused, 0, sizeof(slot_refused));
}

void skies_new_game_plus_note_slot(int slot, const unsigned char *image) {
    if (picking && slot >= 0 && slot < SLOTS) {
        slot_refused[slot] = !flag_in(image, FLAG_SOLTIS);
    }
}

int skies_new_game_plus_refuses(int slot) {
    if (!picking || slot < 0 || slot >= SLOTS || !slot_refused[slot]) {
        return 0;
    }
    skies_save_state_notice_for("New Game+ needs a save from Soltis, at the story's end", 4.0f);
    return 1;
}

/*
 * skies_new_game_plus_take (port; --new-game-plus).
 * Game: none. Called where a loaded save would be restored (save_restore_game_from_image).
 * In: the save's image, host order.
 * Out: 1 when New Game+ was picked: the save is not restored, so nothing of the old game is
 *   left in the running one. 0 otherwise.
 * Side effects: keeps the save's game_progress, its count and which characters have travelled
 *   with Vyse, for skies_new_game_plus_begin.
 * Confirmed: see docs/new-game-plus.md.
 */
int skies_new_game_plus_take(const unsigned char *image) {
    int i;

    if (!picking) {
        return 0;
    }
    memcpy(&taken_progress, image + IMAGE_PROGRESS, sizeof(taken_progress));
    taken_cycle = memcmp(image + IMAGE_TAG, TAG, sizeof(TAG)) == 0 ? image[IMAGE_TAG + 4] : 0;
    taken_members = 0;
    for (i = 0; i < CHARACTERS; i++) {
        if (flag_in(image, FLAG_HAS_BEEN + i) || flag_in(image, FLAG_IN_PARTY + i)) {
            taken_members |= 1 << i;
        }
    }
    picking = 0;
    taken = 1;
    return 1;
}

int skies_new_game_plus_taken(void) { return taken; }

/* --- the new game --- */

/* A character as they were, healed. What the story hands out again starts over: the moon stone
 * in the weapon, and the counts of this playthrough. */
static void give_character(CharacterRecord *to, const CharacterRecord *from) {
    CharacterRecord fresh = *to;

    *to = *from;
    memcpy(to->name, fresh.name, sizeof(to->name)); /* in this game's language */
    to->weapon_element = fresh.weapon_element;
    to->knock_outs = fresh.knock_outs;
    to->enemies_defeated = fresh.enemies_defeated;
    to->hp = to->max_hp;
    to->mp = to->max_mp;
}

/* The first armor (+0x14) or accessory (+0x16) of a character, where party_add_member_with_defaults
 * reads it. */
static short first_piece(int member, int offset) {
    short id;

    memcpy(&id, character_records + member * 0x98 + offset, sizeof(id));
    return id;
}

/* A character who leaves the story's party leaves their armor and accessory in the bag
 * (party_remove_member empties both slots), and is bare after coming back too, until the player
 * dresses them. They would join bare where a plain game gives them their first ones, so
 * they wear those, out of the bag if they lie there: party_add_member puts them back in. */
static void dress(CharacterRecord *character, int member) {
    if (character->armor == -1) {
        character->armor = first_piece(member, 0x14);
        if (character->armor != -1) {
            inventory_take_category1(character->armor);
        }
    }
    if (character->accessory == -1) {
        character->accessory = first_piece(member, 0x16);
        if (character->accessory != -1) {
            inventory_take_category2(character->accessory);
        }
    }
}

/*
 * skies_new_game_plus_begin (port; --new-game-plus).
 * Game: none. Called once title_front_state14_clear_for_new_game has cleared everything.
 * In: what skies_new_game_plus_take kept.
 * Out: none.
 * Side effects: in a plain new game, marks it plain. Else writes the carried characters, the
 *   weapon, armor, accessory and item lists, the gold and Cupil's form into game_progress.
 *   The gear the last party wore leaves the lists, because party_add_member puts it back as
 *   each of them joins. An empty armor or accessory slot gets the character's first piece.
 * Confirmed: see docs/new-game-plus.md.
 */
void skies_new_game_plus_begin(void) {
    const GameProgress *from = &taken_progress;
    int i;

    cycle = 0;
    members = 0;
    if (!taken) {
        return;
    }
    taken = 0;
    cycle = taken_cycle < 99 ? taken_cycle + 1 : 99;
    members = taken_members;
    for (i = 0; i < CHARACTERS; i++) {
        if (members & (1 << i)) {
            give_character(&game_progress.characters[i], &from->characters[i]);
        }
    }
    memcpy(game_progress.cells_354, from->cells_354, sizeof(from->cells_354));
    memcpy(game_progress.cells_494, from->cells_494, sizeof(from->cells_494));
    memcpy(game_progress.cells_5D4, from->cells_5D4, sizeof(from->cells_5D4));
    memcpy(game_progress.cells_714, from->cells_714, sizeof(from->cells_714));
    for (i = 0; i < 4; i++) {
        const int member = from->party[i];

        if (member >= 0 && member < CHARACTERS) {
            inventory_take_category0(from->characters[member].weapon);
            inventory_take_category1(from->characters[member].armor);
            inventory_take_category2(from->characters[member].accessory);
        }
    }
    for (i = 0; i < CHARACTERS; i++) {
        if (members & (1 << i)) {
            dress(&game_progress.characters[i], i);
        }
    }
    game_progress.gold = from->gold;
    game_progress.cupil_weapon = from->cupil_weapon;
    game_progress.abirik_chams = from->abirik_chams;
    game_progress.chams = from->chams < CHAMS_MOST ? from->chams : CHAMS_MOST;
    game_progress.value_B50 = (signed char)(from->value_B50 & CUPIL_LINKS);
    party_refresh_summary();
    skies_log(SKIES_LOG_INFO, MODULE, "New Game+ %d: characters %02x, Vyse at level %d, %d gold", cycle, members,
              game_progress.characters[0].level, game_progress.gold);
}

int skies_new_game_plus_carried(int member) {
    return cycle != 0 && member >= 0 && member < CHARACTERS && (members & (1 << member)) != 0;
}

/* --- the enemies --- */

static float story_level(void) {
    int flag;

    for (flag = SKIES_NGP_STORY_FLAGS - 1; flag > 0; flag--) {
        if ((event_flag_bits[flag >> 5] >> (flag & 31)) & 1) {
            break;
        }
    }
    return skies_ngp_story_level(flag);
}

/* The party's average level and, in *count, how many are in it (0 with none). */
static float party_level(int *count) {
    int sum = 0;
    int i;

    *count = 0;
    for (i = 0; i < 4; i++) {
        const int member = game_progress.party[i];

        if (member >= 0 && member < CHARACTERS) {
            sum += game_progress.characters[member].level;
            (*count)++;
        }
    }
    return *count == 0 ? 0.0f : (float)sum / (float)*count;
}

static float target_level(float story) {
    int count;
    const float party = party_level(&count);

    return count == 0 ? story : skies_ngp_target_level(story, party, cycle);
}

static void scale_stat(short *base, short *now, float ratio) {
    *base = (short)skies_ngp_scaled(*base, ratio, STAT_MOST);
    *now = *base;
}

/*
 * skies_new_game_plus_enemy (port; New Game+).
 * Game: none. Called when an enemy has its numbers from its record (battle_member_init_enemy).
 * In: the enemy; the story's flags; the party's levels.
 * Out: none.
 * Side effects: in a New Game+, multiplies its HP, will, quick, attack, defense and magic
 *   defense by what a party gains between the place's level and this party's, so a fight stays
 *   what it was, and a boss as far above its soldiers. Vigor, agile, hit and dodge stay, and so do its
 *   actions, its resistances and its drops.
 * Confirmed: see docs/new-game-plus.md.
 */
void skies_new_game_plus_enemy(SkiesBattleMember *member) {
    float story;
    float target;
    float ratio;
    float wits;
    SkiesBattleMember before;

    if (cycle == 0) {
        return;
    }
    before = *member;
    story = story_level();
    target = target_level(story);
    ratio = skies_ngp_stat_ratio(story, target);
    wits = skies_ngp_wits_ratio(story, target);
    member->hp_max = skies_ngp_scaled(before.hp_max, skies_ngp_hp_ratio(story, target), HP_MOST);
    member->hp = member->hp_max;
    scale_stat(&member->base_stats[1], &member->stats[1], wits);    /* will */
    scale_stat(&member->base_stats[4], &member->stats[4], wits);    /* quick */
    scale_stat(&member->base_extras[0], &member->extras[0], ratio); /* attack */
    scale_stat(&member->base_extras[1], &member->extras[1], ratio); /* defense */
    scale_stat(&member->base_extras[2], &member->extras[2], ratio); /* magic defense */
    skies_log(SKIES_LOG_INFO, MODULE,
              "enemy: level %.1f to %.1f, x%.2f: HP %d to %d, attack %d to %d, defense %d to %d, magic defense %d to "
              "%d, will %d to %d, quick %d to %d",
              (double)story, (double)target, (double)ratio, before.hp_max, member->hp_max, before.base_extras[0],
              member->base_extras[0], before.base_extras[1], member->base_extras[1], before.base_extras[2],
              member->base_extras[2], before.base_stats[1], member->base_stats[1], before.base_stats[4],
              member->base_stats[4]);
}

/* The experience of a defeated enemy: worth as much of a level to this party as it was to the
 * one that met it first, until the battle has given everyone a tenth of a level. */
int skies_new_game_plus_exp(int exp, int so_far) {
    float story;
    float party;
    int count;

    if (cycle == 0) {
        return exp;
    }
    story = story_level();
    party = party_level(&count);
    /* The battle's sum is shared out among those standing at its end. */
    return skies_ngp_exp(exp, skies_ngp_exp_ratio(growth_tables->exp[0], story, target_level(story)),
                         so_far, count * skies_ngp_exp_most(growth_tables->exp[0], party));
}

/* --- the save --- */

void skies_new_game_plus_stamp(unsigned char *image) {
    if (cycle != 0) {
        memcpy(image + IMAGE_TAG, TAG, sizeof(TAG));
        image[IMAGE_TAG + 4] = (unsigned char)cycle;
        image[IMAGE_TAG + 5] = (unsigned char)members;
    }
}

void skies_new_game_plus_restore(const unsigned char *image) {
    const int tagged = memcmp(image + IMAGE_TAG, TAG, sizeof(TAG)) == 0;

    cycle = tagged ? image[IMAGE_TAG + 4] : 0;
    members = tagged ? image[IMAGE_TAG + 5] : 0;
}
