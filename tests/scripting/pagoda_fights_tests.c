/*
 * The Twin Dragon Pagoda's seven fights (assets/mods/twin_dragon_pagoda/enemies.lua,
 * docs/twin-dragon-pagoda.md slice 3), loaded as the game loads the bundled mod and played
 * out, thousands of rounds of each, on a stand-in battle:
 *
 *   - each fight's flag picks its row, and the row names only enemies the mod adds;
 *   - at every level the stats are whole, in range and never fall as the party grows;
 *   - no decision fails, and none is an action its source's program does not have. A copy
 *     looks like its source and has its motions alone, so such an action would stall the
 *     battle: nothing else says so before a player meets it. One with a model of its own does
 *     what BODIES lists instead, and its action records name each of its own moves;
 *   - each guardian keeps the rules its comments promise, in a first battle and in one that
 *     follows a lost one, whether or not it was asked in the first round;
 *   - it keeps them under --live-battles too, where a round is the time between two bells and an
 *     enemy may choose more than once in it, or not at all;
 *   - none changes its ratings once the party has chosen by them.
 *
 * Nothing here comes from a disc. The story-battle file is made up (the ten enemies the mod
 * copies, each a record of zeros but for a number), the moves and spells are numbered here,
 * and SOURCES lists by name what each source's program does, as the mod's own table does.
 * tools/checks.sh builds and runs it under the units-only preset:
 *
 *     cmake --build --preset units-only --target pagoda_fights_tests
 *     build/units-only/pagoda_fights_tests [-v]
 *
 * -v prints what each enemy did, counted.
 */

#include "enemy_api.h"
#include "enemy_program.h"
#include "enemy_tables.h"
#include "script_api_generated.h"
#include "scripting.h"
#include "tables.h"

#include "lauxlib.h"
#include "lua.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static int verbose;
static char reports[16384];

#define CHECK(condition, ...)                                                                                          \
    do {                                                                                                               \
        static int seen; /* a broken rule breaks in many battles: the first two of each check */                       \
        if (!(condition)) {                                                                                            \
            failures++;                                                                                                \
            if (seen++ < 2) {                                                                                          \
                printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                            \
                printf(__VA_ARGS__);                                                                                   \
                printf("\n");                                                                                          \
            }                                                                                                          \
        }                                                                                                              \
    } while (0)

/* --------------------------------------------------------------------------- */
/* What the disc has, by name */

/* The commands an ai's answer stands for (battle_ai_assign_enemy_command, board_ai.c): a move is
 * its number, a spell 0x1F4 and its number, then attack and guard. */
enum { SPELL = 0x1F4, ATTACK = 0x226, GUARD = 0x227 };

static const char *const MOVES[] = {
    "assess_damage_34", "blast_breath", "bodyguard_282", "bodyguard_308", "call_allies_67", "circle_of_panic",
    "counter_stance_21", "death_strike", "feather_slash", "golden_flurry", "ring_of_sleep", "sonic_wave",
    "tackle", "terrible_bite_64", "thunder_of_fury", "wind_slash", NULL};
static const char *const SPELLS[] = {"drilnos", "electres", "electrulen", "eternes", "increm", "incremus", "noxus",
                                     "pyrulen", "quika", "sacres", "sacrum", "slipara", "sylenis", "wevlen",
                                     "wevlum", NULL};

/* The mod's own moves, by their numbers past the disc's 309 (tables/twin_dragons.lua, guardians.lua). */
static const struct {
    int number;
    const char *name;
} OWN_MOVES[] = {{309, "golden_breath"},    {310, "golden_fang"},      {311, "moonlight_breath"}, {312, "silver_fang"},
                 {313, "moonlit_balm"},     {314, "call_of_the_twin"}, {315, "twin_thunder"},
                 {316, "drum_roll"},        {317, "thunderclap"},      {318, "club_smash"},
                 {319, "thunder_drum"},     {320, "yellow_moonbeam"},  {321, "green_moonbeam"},
                 {322, "blue_moonbeam"},    {323, "red_moonbeam"},     {324, "silver_moonbeam"},
                 {325, "purple_moonbeam"},
                 {326, "shattered_moon"},   {327, "glint"},            {328, "moonlight"},
                 {329, "gale_fan"},         {330, "crow_call"},        {331, "wind_scythe"},
                 {332, "falling_star"},     {333, "feather_dart"},
                 {334, "lullaby"},          {335, "frost_wing"},       {336, "frozen_dream"},
                 {337, "moon_feather"},     {338, "gathering_storm"},  {339, "heavens_lance"},
                 {340, "twin_hoof"},        {341, "storm_mantle"},     {342, "thunder_gallop"},
                 {343, "mist_call"},        {344, "mist_balm"},        {345, "breath_of_three"},
                 {346, "crushing_coil"},    {347, "hushing_mist"}};
enum { OWN_MOVE_COUNT = sizeof(OWN_MOVES) / sizeof(OWN_MOVES[0]) };

/* The enemies the mod copies, and every action their programs have. */
#define MOST_ACTIONS 10
static const struct Source {
    int id;
    const char *actions[MOST_ACTIONS];
} SOURCES[] = {
    {60, {"attack", "guard", "counter_stance_21", "wind_slash"}},
    {100, {"attack", "guard", "death_strike", "sylenis", "wevlen"}},
    {128, {"attack", "assess_damage_34", "thunder_of_fury"}},
    {131, {"attack", "guard", "electres", "sonic_wave", "tackle"}},
    {137, {"attack", "guard", "circle_of_panic", "feather_slash", "ring_of_sleep"}},
    {147, {"guard", "call_allies_67", "increm", "quika", "sacres", "wevlum"}},
    {150, {"attack", "blast_breath", "terrible_bite_64"}},
    {193, {"attack", "bodyguard_282", "bodyguard_308", "golden_flurry", "electrulen", "eternes", "slipara"}},
    {223, {"drilnos", "incremus", "noxus", "pyrulen", "sacrum", "sylenis"}},
    {248, {"attack", "guard", "counter_stance_21", "wind_slash"}},
};
enum { SOURCE_COUNT = sizeof(SOURCES) / sizeof(SOURCES[0]) };

/* The enemies with a model of their own, which do what its files hold and nothing of their source's. */
static const struct Body {
    int id, model, squares, flags;
    const char *actions[MOST_ACTIONS];
} BODIES[] = {
    {49, 302, 2, 0x845, {"attack", "drum_roll", "thunderclap", "club_smash", "thunder_drum"}},
    {50, 303, 2, 0x8A4,
     {"yellow_moonbeam", "green_moonbeam", "blue_moonbeam", "red_moonbeam", "silver_moonbeam", "purple_moonbeam",
      "shattered_moon", "glint", "moonlight"}},
    {51, 304, 2, 0x845, {"attack", "gale_fan", "crow_call", "wind_scythe", "falling_star"}},
    {52, 305, 1, 0x865, {"attack", "guard", "feather_dart"}},
    {53, 306, 2, 0x845, {"attack", "lullaby", "frost_wing", "frozen_dream", "moon_feather"}},
    {54, 307, 2, 0x845,
     {"attack", "gathering_storm", "heavens_lance", "twin_hoof", "storm_mantle", "thunder_gallop"}},
    {55, 308, 2, 0x8A4, {"attack", "guard", "mist_call", "mist_balm", "breath_of_three", "crushing_coil"}},
    {56, 309, 1, 0x8A4, {"attack", "guard", "hushing_mist"}},
    {57, 300, 3, 0x865, {"attack", "golden_breath", "golden_fang", "twin_thunder"}},
    {58, 301, 3, 0x865,
     {"attack", "guard", "moonlight_breath", "silver_fang", "moonlit_balm", "call_of_the_twin"}},
};
enum { BODY_COUNT = sizeof(BODIES) / sizeof(BODIES[0]) };

/* The moons of Utsusemi's mirror, in the order of the parts of her model from FIRST_MOON on (enemies.lua) and
 * of her beams from 320 on: which of the six ratings each moon's stone has. */
enum { MOONS = 6, FIRST_BEAM = 320 };
static const int MOON_STONE[MOONS] = {4, 0, 3, 1, 5, 2};

/* The feathers on Shirasagi's back, in the order of the parts of her model from FIRST_FEATHER on. */
enum { FEATHERS = 3 };

/* The summon moves, and the enemy the disc's move table, or the mod's, gives each. */
static const struct {
    const char *move;
    int brings;
} SUMMONS[] = {{"bodyguard_282", 248}, {"bodyguard_308", 250}, {"call_allies_67", 60}, {"crow_call", 52},
               {"call_of_the_twin", 57}, {"mist_call", 56}};

/* The fights: the flag an altar sets, the enemies its row must name, what a summon of the
 * disc's enemy brings there, and with how much of its HP in a hundred. */
static const struct Fight {
    const char *name;
    int flag;
    int enemies[3];
    int summon, instead, comes_with;
} FIGHTS[] = {
    {"Ikazuchi", 0xD20, {49}, 0, 0, 100},          {"Utsusemi", 0xD21, {50}, 0, 0, 100},
    {"Hayate", 0xD22, {51, 52, 52}, 52, 52, 100},  {"Shirasagi", 0xD23, {53}, 0, 0, 100},
    {"Raikirin", 0xD24, {54}, 0, 0, 100},          {"Kiri-orochi", 0xD25, {55, 56, 56}, 56, 56, 100},
    {"the twins", 0xD26, {57, 58}, 57, 57, 40},
};
enum { FIGHT_COUNT = sizeof(FIGHTS) / sizeof(FIGHTS[0]) };

static int number_of(const char *const *names, const char *name) {
    for (int i = 0; names[i] != NULL; i++) {
        if (strcmp(names[i], name) == 0) {
            return i + 1;
        }
    }
    return -1;
}

static int command_of(const char *action) {
    if (strcmp(action, "attack") == 0) {
        return ATTACK;
    }
    if (strcmp(action, "guard") == 0) {
        return GUARD;
    }
    for (int i = 0; i < OWN_MOVE_COUNT; i++) {
        if (strcmp(OWN_MOVES[i].name, action) == 0) {
            return OWN_MOVES[i].number;
        }
    }
    return number_of(MOVES, action) > 0 ? number_of(MOVES, action) : SPELL + number_of(SPELLS, action);
}

static const char *action_of(int command) {
    static char unknown[32];
    int moves = 0, spells = 0;
    while (MOVES[moves] != NULL) {
        moves++;
    }
    while (SPELLS[spells] != NULL) {
        spells++;
    }
    if (command == ATTACK || command == GUARD) {
        return command == ATTACK ? "attack" : "guard";
    }
    if (command >= 1 && command <= moves) {
        return MOVES[command - 1];
    }
    for (int i = 0; i < OWN_MOVE_COUNT; i++) {
        if (OWN_MOVES[i].number == command) {
            return OWN_MOVES[i].name;
        }
    }
    if (command > SPELL && command <= SPELL + spells) {
        return SPELLS[command - SPELL - 1];
    }
    snprintf(unknown, sizeof(unknown), "command %d", command);
    return unknown;
}

/* --------------------------------------------------------------------------- */
/* The made-up disc, and the mod beside it */

enum { ROWS = 256, ROW_SIZE = 0x25, ROWS_AT = 0x640, RECORDS_AT = ROWS_AT + ROWS * ROW_SIZE };
static unsigned char epevent[RECORDS_AT + SOURCE_COUNT * SKIES_ENEMY_RECORD_SIZE];
static SkiesEnemyBlock rows;
static const SkiesTableDef *layout;

static void put32(unsigned char *p, uint32_t value) {
    p[0] = (unsigned char)(value >> 24);
    p[1] = (unsigned char)(value >> 16);
    p[2] = (unsigned char)(value >> 8);
    p[3] = (unsigned char)value;
}
static int get16(const unsigned char *p) { return (short)(p[0] << 8 | p[1]); }
static int get32(const unsigned char *p) { return (int)((uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]); }

static unsigned char *source_record(int source) {
    for (int i = 0; i < SOURCE_COUNT; i++) {
        if (SOURCES[i].id == source) {
            return epevent + RECORDS_AT + i * SKIES_ENEMY_RECORD_SIZE;
        }
    }
    return NULL;
}

static void make_epevent(void) {
    memset(epevent, 0xFF, sizeof(epevent));
    for (int i = 0; i < SOURCE_COUNT; i++) {
        unsigned char *record = epevent + RECORDS_AT + i * SKIES_ENEMY_RECORD_SIZE;
        put32(epevent + i * 8, (uint32_t)SOURCES[i].id);
        put32(epevent + i * 8 + 4, (uint32_t)(record - epevent));
        memset(record, 0, SKIES_ENEMY_RECORD_SIZE);
        record[0x1D] = (unsigned char)SOURCES[i].id; /* its rank: no two records alike */
        for (int status = 0; status < 16; status++) {
            record[0x39 + 2 * status] = 5; /* each status can take hold of it */
        }
    }
    for (int row = 0; row < ROWS; row++) {
        memset(epevent + ROWS_AT + row * ROW_SIZE, 0, 4);
    }
}

static int write_file(const char *dir, const char *folder, const char *name, const char *text) {
    char path[1300];
    FILE *file;
    snprintf(path, sizeof(path), "%s/%s", dir, folder);
    if (text == NULL || !skies_script_make_folders(path)) {
        return 0;
    }
    snprintf(path, sizeof(path), "%s/%s/%s", dir, folder, name);
    file = fopen(path, "wb");
    if (file == NULL) {
        return 0;
    }
    fputs(text, file);
    return fclose(file) == 0;
}

/* The made-up epevent.evp itself, for tools/bench (docs/offline-bench.md), whose fights load it. */
static int write_epevent(const char *dir) {
    char path[1300];
    FILE *file;
    size_t written;
    snprintf(path, sizeof(path), "%s/epevent.evp", dir);
    file = fopen(path, "wb");
    if (file == NULL) {
        return 0;
    }
    written = fwrite(epevent, 1, sizeof(epevent), file);
    return fclose(file) == 0 && written == sizeof(epevent);
}

static char *read_file(const char *path) {
    FILE *file = fopen(path, "rb");
    char *text = NULL;
    long length;
    if (file == NULL) {
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    length = ftell(file);
    fseek(file, 0, SEEK_SET);
    text = calloc(1, (size_t)length + 1);
    if (text != NULL && fread(text, 1, (size_t)length, file) != (size_t)length) {
        free(text);
        text = NULL;
    }
    fclose(file);
    return text;
}

static int write_names(const char *dir, const char *file, const char *const *names) {
    char text[2048];
    size_t used = (size_t)snprintf(text, sizeof(text), "return {\n");
    for (int i = 0; names[i] != NULL; i++) {
        used += (size_t)snprintf(text + used, sizeof(text) - used, "  %s = %d,\n", names[i], i + 1);
    }
    snprintf(text + used, sizeof(text) - used, "}\n");
    return write_file(dir, "retail/names", file, text);
}

/* <dir>/retail as an extraction would write it, and the bundled mod turned on beside it. */
static int make_folder(const char *dir) {
    static char text[1 << 20];
    char *lua = skies_enemy_block_to_lua(&rows, epevent);
    char *mod = read_file(SKIES_PAGODA_MOD "/enemies.lua"), *about = read_file(SKIES_PAGODA_MOD "/mod.txt");
    size_t used = 0;
    int ok = lua != NULL;

    if (ok) {
        used = (size_t)snprintf(text, sizeof(text), "%s", lua);
    }
    for (int i = 0; i < SOURCE_COUNT && ok && used < sizeof(text); i++) {
        used += (size_t)snprintf(text + used, sizeof(text) - used,
                                 "enemy { source = { id = %d, program = %d, record = 0x%016llX },\n"
                                 "  stats = { rank = %d }, ai = function() return guard() end }\n",
                                 SOURCES[i].id, 0x7000 + i,
                                 (unsigned long long)skies_enemy_record_fingerprint(source_record(SOURCES[i].id)),
                                 SOURCES[i].id);
    }
    ok &= used < sizeof(text) && write_file(dir, "retail/battle", "epevent.lua", text);
    ok &= write_names(dir, "moves.lua", MOVES) && write_names(dir, "spells.lua", SPELLS);
    ok &= write_file(dir, "mods/twin_dragon_pagoda", "enemies.lua", mod);
    ok &= write_file(dir, "mods/twin_dragon_pagoda", "mod.txt", about);
    ok &= write_file(dir, "mods", "load_order.txt", "twin_dragon_pagoda\n");
    free(lua);
    free(mod);
    free(about);
    return ok;
}

/* --------------------------------------------------------------------------- */
/* The stand-in battle */

/* The story the mod reads: which fight was asked for, and the party. */
static int story_flag, story_level, story_practice;
static int story_reads_flag(int number) { return number == story_flag || (number == 0xD3F && story_practice); }
static int story_reads_byte(int index) { return index * 0; }
static int story_reads_level(int member) { return member < 4 ? story_level : 1; }
static int story_reads_party(int slot) { return slot < 4 ? slot : -1; }
static const SkiesEnemyGame story = {story_reads_flag, story_reads_byte, story_reads_level, story_reads_party};

/* The same numbers every run, on every system. */
static uint32_t random_state = 20261224;
static int roll(int below) {
    random_state = random_state * 1664525u + 1013904223u;
    return (int)((random_state >> 16) % (uint32_t)below);
}

enum { SILENCE = 0x200, ASLEEP = 0x400 }; /* bits of a fighter's status word */

/* One of the ten enemies as the last battle loaded it. */
typedef struct Kind {
    int id, source;
    const char *const *actions; /* what it can do: its own body's, or its source's program's */
    uint64_t scope;
    int hp, elements[6], tally[MOST_ACTIONS];
} Kind;
#define KIND_COUNT 10
static Kind kinds[KIND_COUNT];

typedef struct Fighter {
    Kind *kind; /* NULL: an empty slot */
    int hp, able, status;
    int moved;           /* the round's mark: used an enemy move since the marks were cleared */
    int turns, last;     /* how often it was asked in this battle, and what it chose last */
    int asked;           /* the round it was last asked in */
    int moved_in;        /* the round its last enemy move was carried out in, 0 for none */
    int chose_in;        /* and the round it last chose one in */
    int owed;            /* and its last wind-up, 0 once the blow it announces is chosen */
    int healed;          /* the turn of its last Moonlight, or Moonlit Balm, 0 for none */
    int missed;          /* Kiri-orochi: how many rounds in a row began with a shade gone, since his last call */
    int called_in;       /* the round he last chose Mist Call in, */
    int balmed_in;       /* and Mist Balm, 0 for none */
    int mist;            /* and whether the mist runs from his jaws */
    int aimed;           /* whom its last command was for, a picker */
    int alone;           /* Ginryu: the turn it first found itself alone, 0 for none */
    int called;          /* and whether its twin has come back */
    int elements[6];     /* its ratings now, which the second screen's chips show */
    int shown[6];        /* and as they were when the party chose its commands */
    int moon, moons;     /* Utsusemi: the moon in her mirror, and how many stand in it */
    int wind, winds;     /* Hayate: whether the whirlwind is round him, and how often he said so this round */
    int spent;           /* Shirasagi: how many of her feathers she has used */
    int feathers, halo;  /* and which are on her back, by bits, and whether the halo stands behind her */
    int wrapped;         /* Raikirin: whether he has made his Storm Mantle */
    int mantle, charge;  /* and whether it is seen on him, and the bolt on his horn */
    int told;            /* and how often the two of them said so this round */
} Fighter;

typedef struct Battle {
    const struct Fight *fight;
    Fighter slots[8]; /* the game's slots 4 to 11 */
    int round, acting;
    int asleep[4]; /* the party, whose four always stand */
} Battle;

static Kind *kind_of(int id) {
    for (int i = 0; i < KIND_COUNT; i++) {
        if (kinds[i].id == id) {
            return &kinds[i];
        }
    }
    return NULL;
}

/* battle_slot_is_able counts the standing (not fallen, not dismissed). */
static int standing(const Battle *battle) {
    int count = 0;
    for (int i = 0; i < 8; i++) {
        count += battle->slots[i].kind != NULL && battle->slots[i].able;
    }
    return count;
}

static int free_slot(const Battle *battle) {
    for (int i = 0; i < 8; i++) {
        if (battle->slots[i].kind == NULL || (!battle->slots[i].able && skies_enemy_event_row_fills_fallen(255))) {
            return i;
        }
    }
    return -1;
}

static int answer(void *context, int index) {
    const Battle *battle = context;
    const Fighter *self = &battle->slots[battle->acting];
    const SkiesApiEntry *test = &skies_api_tests[index];

    if (strcmp(test->method, "chance") == 0) {
        return roll(100) < test->arg;
    }
    if (strcmp(test->method, "round_is") == 0) {
        return battle->round == test->arg;
    }
    if (strcmp(test->method, "is_last_enemy") == 0) {
        return standing(battle) == 1;
    }
    if (strcmp(test->method, "count_is") == 0 && test->object == SKIES_API_ENEMIES) {
        return standing(battle) == test->arg;
    }
    if (strcmp(test->method, "room_to_summon") == 0) {
        return free_slot(battle) >= 0;
    }
    if (strcmp(test->method, "used_move_this_round") == 0) {
        return self->moved;
    }
    if (strcmp(test->method, "has_status") == 0 && test->object == SKIES_API_SELF) {
        return (self->status & test->arg) != 0;
    }
    if (strcmp(test->method, "any_hp_at_most") == 0 && test->object == SKIES_API_ENEMIES) {
        for (int i = 0; i < 8; i++) {
            const Fighter *other = &battle->slots[i];
            if (other->kind != NULL && other->able && other->hp * test->denominator <= other->kind->hp * test->arg) {
                return 1;
            }
        }
        return 0;
    }
    CHECK(0, "%s: the stand-in battle has no answer for %s: give it one", battle->fight->name, test->lua);
    return 0;
}

static int hp_percent(void *context) {
    const Battle *battle = context;
    const Fighter *self = &battle->slots[battle->acting];
    return (int)((long long)self->hp * 100 / self->kind->hp);
}

static void set_elements(void *context, const int ratings[6]) {
    Battle *battle = context;
    memcpy(battle->slots[battle->acting].elements, ratings, sizeof(battle->slots[0].elements));
}

static int sleepers(const Battle *battle) {
    return battle->asleep[0] + battle->asleep[1] + battle->asleep[2] + battle->asleep[3];
}

static int with_status(void *context, unsigned int bits) {
    CHECK(bits == ASLEEP, "the stand-in party has no status 0x%X: give it one", bits);
    return sleepers(context);
}

/* Utsusemi has parts to show, the moons of her mirror, Hayate one, the whirlwind, Shirasagi her feathers and the
 * halo, Raikirin his mantle and the bolt he holds, and Kiri-orochi the mist at his jaws; where they are in their
 * models is mod_fighters_tests.c's to say. */
static int first_moon, wind_part, first_feather, halo_part, mantle_part, charge_part, mist_part;
static void show_part(void *context, int number, int shown) {
    Battle *battle = context;
    Fighter *self = &battle->slots[battle->acting];
    const int moon = number - first_moon;
    if (self->kind->id == 51 && number == wind_part) {
        self->wind = shown;
        self->winds++;
        return;
    }
    if (self->kind->id == 53 && number == halo_part) {
        self->halo = shown;
        self->told++;
        return;
    }
    if (self->kind->id == 53 && number >= first_feather && number < first_feather + FEATHERS) {
        self->feathers &= ~(1 << (number - first_feather));
        self->feathers |= (shown != 0) << (number - first_feather);
        self->told++;
        return;
    }
    if (self->kind->id == 54 && (number == mantle_part || number == charge_part)) {
        *(number == mantle_part ? &self->mantle : &self->charge) = shown;
        self->told++;
        return;
    }
    if (self->kind->id == 55 && number == mist_part) {
        self->mist = shown;
        self->told++;
        return;
    }
    if (self->kind->id != 50 || moon < 0 || moon >= MOONS) {
        CHECK(0, "enemy %d shows or hides the part %d of its model", self->kind->id, number);
        return;
    }
    self->moons += shown != 0;
    self->moon = shown ? moon : self->moon;
}

static void stand(Fighter *slot, int id) {
    memset(slot, 0, sizeof(*slot));
    slot->kind = kind_of(id);
    slot->able = 1;
    if (slot->kind != NULL) {
        slot->hp = slot->kind->hp;
        memcpy(slot->elements, slot->kind->elements, sizeof(slot->elements));
    }
}

/* Every added enemy's record, written as each load of epevent.evp writes it. */
static void load_records(lua_State *L, unsigned char loaded[KIND_COUNT][SKIES_ENEMY_RECORD_SIZE]) {
    int pairs[32][2];
    int count = skies_enemy_event_additions(pairs, 32);
    CHECK(count == KIND_COUNT, "the mod adds %d enemies, not %d: %s", count, KIND_COUNT, reports);
    for (int i = 0; i < count && i < KIND_COUNT; i++) {
        unsigned char *record = loaded[i];
        const uint64_t place = skies_enemy_added_place(pairs[i][0]);
        const char *where = NULL;
        char error[512] = "";
        uint64_t fingerprint;
        if (source_record(pairs[i][1]) == NULL) {
            CHECK(0, "enemy %d copies %d, which is not listed in SOURCES", pairs[i][0], pairs[i][1]);
            continue;
        }
        memcpy(record, source_record(pairs[i][1]), SKIES_ENEMY_RECORD_SIZE);
        fingerprint = skies_enemy_record_fingerprint(record);
        CHECK(skies_enemy_stats_write(L, layout, record, SKIES_ENEMY_IN_EVENTS, place, &where, error, sizeof(error)) ==
                  1,
              "enemy %d's stats: %s", pairs[i][0], error);
        kinds[i].id = pairs[i][0];
        kinds[i].source = pairs[i][1];
        kinds[i].actions = NULL;
        for (int k = 0; k < SOURCE_COUNT; k++) {
            kinds[i].actions = SOURCES[k].id == pairs[i][1] ? SOURCES[k].actions : kinds[i].actions;
        }
        for (int k = 0; k < BODY_COUNT; k++) {
            if (BODIES[k].id == pairs[i][0]) {
                kinds[i].actions = BODIES[k].actions;
                CHECK(skies_enemy_event_addition_model(pairs[i][0]) == BODIES[k].model, "enemy %d wears model %d, not %d",
                      pairs[i][0], skies_enemy_event_addition_model(pairs[i][0]), BODIES[k].model);
                CHECK(record[0x15] == BODIES[k].squares && record[0x16] == BODIES[k].squares &&
                          get16(record + 0x1A) == BODIES[k].flags,
                      "enemy %d is %d by %d squares with flags 0x%X", pairs[i][0], record[0x15], record[0x16],
                      get16(record + 0x1A));
            }
        }
        kinds[i].scope = skies_enemy_record_scope_at(fingerprint, SKIES_ENEMY_IN_EVENTS, place);
        kinds[i].hp = get32(record + 0x24);
        for (int k = 0; k < 6; k++) {
            kinds[i].elements[k] = get16(record + 0x2C + 2 * k);
        }
    }
}

/* A fighter's place in the row: inside the board's nine by nine, and nobody else's. One that is called back after a
 * fall stands there again (battle_board_place_at_home). */
static void check_place(const struct Fight *fight, int id, int x, int y, unsigned char taken[11][11]) {
    int squares = 0;
    for (int i = 0; i < BODY_COUNT; i++) {
        squares = BODIES[i].id == id ? BODIES[i].squares : squares;
    }
    CHECK(squares > 0 && x >= 1 && y >= 1 && x + squares <= 10 && y + squares <= 10,
          "%s: enemy %d, %d squares wide, stands at %d, %d: off the board", fight->name, id, squares, x, y);
    for (int i = x; i < x + squares && i < 11; i++) {
        for (int j = y; j < y + squares && j < 11; j++) {
            CHECK(!taken[i][j], "%s: enemy %d at %d, %d stands on enemy %d", fight->name, id, x, y, taken[i][j]);
            taken[i][j] = (unsigned char)id;
        }
    }
}

/* The battle an altar asks for: story battle 255 loads with the fight's flag set. */
static int begin(lua_State *L, Battle *battle, const struct Fight *fight, int level) {
    static unsigned char loaded[KIND_COUNT][SKIES_ENEMY_RECORD_SIZE];
    static unsigned char file[sizeof(epevent)];
    const unsigned char *row = file + ROWS_AT + 255 * ROW_SIZE;
    const char *where = NULL;
    char error[512] = "";
    unsigned char taken[11][11] = {{0}};
    int named = 0;

    story_flag = fight->flag;
    story_level = level;
    memcpy(file, epevent, sizeof(file));
    CHECK(skies_enemy_block_write(L, &rows, file, &where, error, sizeof(error)) == 1, "%s: the rows: %s", fight->name,
          error);
    load_records(L, loaded);
    memset(battle, 0, sizeof(*battle));
    battle->fight = fight;
    for (int s = 0; s < 4; s++) {
        CHECK(row[1 + s * 3] == 254, "%s: party slot %d names member %d, not whoever is there", fight->name, s,
              row[1 + s * 3]);
    }
    for (int s = 4; s <= 10; s++) {
        const unsigned char *slot = row + 1 + s * 3;
        if (slot[0] == 255) {
            continue;
        }
        CHECK(s - 4 < 3 && slot[0] == fight->enemies[s - 4], "%s: slot %d holds enemy %d", fight->name, s, slot[0]);
        CHECK(kind_of(slot[0]) != NULL, "%s: slot %d names enemy %d, which the mod does not add", fight->name, s,
              slot[0]);
        if (kind_of(slot[0]) == NULL) {
            return 0;
        }
        check_place(fight, slot[0], slot[1], slot[2], taken);
        stand(&battle->slots[s - 4], slot[0]);
        named++;
    }
    CHECK(named == (fight->enemies[0] != 0) + (fight->enemies[1] != 0) + (fight->enemies[2] != 0),
          "%s: its row names %d enemies", fight->name, named);
    for (size_t i = 0; i < sizeof(SUMMONS) / sizeof(SUMMONS[0]); i++) {
        const int brings = SUMMONS[i].brings;
        const int expected = fight->summon == brings ? fight->instead : brings;
        CHECK(skies_enemy_event_row_summon_instead(255, brings) == expected, "%s: a summon of %d brings %d, not %d",
              fight->name, brings, skies_enemy_event_row_summon_instead(255, brings), expected);
    }
    CHECK(skies_enemy_event_row_fills_fallen(255) == (fight->summon != 0), "%s: summons_fill_fallen", fight->name);
    CHECK(skies_enemy_event_row_summons_hp(255) == fight->comes_with, "%s: a summoned enemy comes with %d%% of its HP",
          fight->name, skies_enemy_event_row_summons_hp(255));
    return named > 0;
}

/* --------------------------------------------------------------------------- */
/* The guardians' own rules */

enum { ENEMY_ITSELF = -1 /* target.self() */,
       ENEMY_LEAST_HP = 7 /* target.enemy_least_hp() */,
       PARTY_LEAST_HP = 4 /* target.party_least_hp() */,
       PARTY_AWAKE = 16 /* target.random_party_without_status(ASLEEP) */,
       PARTY_ASLEEP = SKIES_ENEMY_PICK_WITH_STATUS + 10 /* target.random_party_with_status(ASLEEP) */,
       /* target.party_best_attack() and target.party_best_magic(), whose names are wrong (enemies.lua) */
       PARTY_BEST_CASTER = 20, PARTY_HARDEST_HITTER = 21 };

static int is(int command, const char *action) { return command == command_of(action); }

static int used_a_move(int command) { return command > 0 && command < SPELL; }

/* The one of its own side with the fewest HP, by the pick of target.enemy_least_hp(). */
static const Fighter *weakest(const Battle *battle, const Fighter *self) {
    const Fighter *least = self;
    for (int i = 0; i < 8; i++) {
        const Fighter *other = &battle->slots[i];
        least = other->kind != NULL && other->able && other->hp < least->hp ? other : least;
    }
    return least;
}

/* Each guardian's comments in enemies.lua, as checks on one decision: `was` is the fighter
 * once asked, `command` and `picker` what it chose and whom for. In a live battle it can be asked
 * again in the same round, so what it has done since the bell counts too. */
static void check_rules(const Battle *battle, const Fighter *was, int command, int picker, const char *when) {
    const char *name = battle->fight->name;
    const int below_half = was->hp * 100LL / was->kind->hp < 50;
    const int others = standing(battle) - 1;
    const int silenced = (was->status & SILENCE) != 0;
    /* It made a move of its own in the round before, or has in this one. */
    const int moved = was->moved_in != 0 && was->moved_in >= battle->round - 1;
    /* What the round before announced comes now, or not at all. */
    const int due = was->owed != 0 && was->owed == battle->round - 1;

    switch (was->kind->id) {
    case 49: { /* Ikazuchi: Drum Roll, really made, and Thunderclap in the next round or not at all; one move a
                * round; silenced, his club alone */
        const int made = was->moved_in == battle->round || was->chose_in == battle->round;
        CHECK(is(command, "thunderclap") == (due && !silenced),
              "%s, %s, round %d: %s, the last Drum Roll in round %d%s", name, when, battle->round, action_of(command),
              was->owed, silenced ? ", silenced" : "");
        CHECK(is(command, "drum_roll") ==
                  (!silenced && !due && !made && was->turns % (below_half ? 2 : 4) == 0),
              "%s, %s, turn %d: %s where the Drum Roll %s%s", name, when, was->turns, action_of(command),
              is(command, "drum_roll") ? "isn't due" : "is due", silenced ? ", silenced" : "");
        CHECK(!made || is(command, "attack"), "%s, %s, round %d: %s, a second move in the round", name, when,
              battle->round, action_of(command));
        CHECK(!silenced || !is(command, "thunder_drum"), "%s, %s: a drum sounds under silence", name, when);
        break;
    }
    case 50: /* Utsusemi: Moonlight below half, two turns between; a beam of the moon in her mirror, which
              * is the stone she turns away (begin_round); Glint for the best caster */
        CHECK(is(command, "moonlight") == (below_half && (was->healed == 0 || was->turns - was->healed >= 3)),
              "%s, %s, turn %d: %s with %d of %d HP, the last Moonlight on turn %d", name, when, was->turns,
              action_of(command), was->hp, was->kind->hp, was->healed);
        CHECK(command < FIRST_BEAM || command >= FIRST_BEAM + MOONS || command - FIRST_BEAM == was->moon,
              "%s, %s: %s with moon %d in the mirror", name, when, action_of(command), was->moon);
        CHECK(!is(command, "glint") || picker == PARTY_BEST_CASTER, "%s, %s: a Glint for picker %d", name, when,
              picker);
        break;
    case 51: /* Hayate: a crow called only when one is missing, and no move two rounds running; the scythe for
              * the best caster, the star for the hardest hitter (his shield: begin_round) */
        CHECK(others < 2 || !is(command, "crow_call"), "%s, %s: calls a third crow", name, when);
        CHECK(!moved || is(command, "attack"), "%s, %s, round %d: %s, after a move in round %d", name, when,
              battle->round, action_of(command), was->moved_in);
        CHECK(others > 0 || moved || is(command, "crow_call"), "%s, %s: alone, and %s", name, when,
              action_of(command));
        CHECK(!is(command, "wind_scythe") || picker == PARTY_BEST_CASTER, "%s, %s: a Wind Scythe for picker %d", name,
              when, picker);
        CHECK(!is(command, "falling_star") || picker == PARTY_HARDEST_HITTER, "%s, %s: a Falling Star for picker %d",
              name, when, picker);
        break;
    case 53: { /* Shirasagi, by threes: the Lullaby on one awake, unless silenced; a feather below half, while she
                * has one; Frozen Dream on a sleeper, and with none Frost Wing. All else is her beak, which leaves
                * the sleepers be (her halo and feathers: begin_round) */
        const int step = was->turns % 3, dreams = sleepers(battle) > 0;
        CHECK(is(command, "lullaby") == (step == 1 && !silenced), "%s, %s, turn %d: %s%s", name, when, was->turns,
              action_of(command), silenced ? ", silenced" : "");
        CHECK(is(command, "moon_feather") == (step == 2 && below_half && was->spent < FEATHERS),
              "%s, %s, turn %d: %s with %d of %d HP and %d feathers used", name, when, was->turns, action_of(command),
              was->hp, was->kind->hp, was->spent);
        CHECK(is(command, "frozen_dream") == (step == 0 && dreams) &&
                  is(command, "frost_wing") == (step == 0 && !dreams),
              "%s, %s, turn %d: %s with %d of the party asleep", name, when, was->turns, action_of(command),
              sleepers(battle));
        CHECK(!is(command, "frozen_dream") || picker == PARTY_ASLEEP, "%s, %s: a Frozen Dream for picker %d", name,
              when, picker);
        CHECK((!is(command, "lullaby") && !is(command, "attack")) || picker == PARTY_AWAKE,
              "%s, %s: %s for picker %d", name, when, action_of(command), picker);
        break;
    }
    case 54: { /* Raikirin: Gathering Storm, really made, and Heaven's Lance in the next round or not at all; below
                * half his mantle first, once; Thunder Gallop only with it; one move a round, and Twin Hoof for the one
                * with the fewest HP (his mantle and the bolt he holds: begin_round) */
        const int made = was->moved_in == battle->round || was->chose_in == battle->round;
        CHECK(is(command, "heavens_lance") == due, "%s, %s, round %d: %s, the last storm gathered in round %d", name,
              when, battle->round, action_of(command), was->owed);
        CHECK(is(command, "storm_mantle") == (below_half && !was->wrapped && !due && !made),
              "%s, %s, round %d: %s with %d of %d HP, the mantle %s", name, when, battle->round, action_of(command),
              was->hp, was->kind->hp, was->wrapped ? "on him" : "not made yet");
        CHECK(!is(command, "thunder_gallop") || was->wrapped, "%s, %s: a Thunder Gallop without the mantle", name,
              when);
        CHECK(!made || is(command, "attack"), "%s, %s, round %d: %s, a second move in the round", name, when,
              battle->round, action_of(command));
        CHECK(!is(command, "twin_hoof") || picker == PARTY_LEAST_HP, "%s, %s: a Twin Hoof for picker %d", name, when,
              picker);
        break;
    }
    case 55: { /* Kiri-orochi: Mist Call in the rounds that begin with the mist at his jaws, first of all he does
                * (begin_round says which those are); the balm for himself or the weakest, at half its HP or less, and
                * never two rounds running; Breath of Three only by three; his coil for the hardest hitter */
        const Fighter *healed = picker == ENEMY_LEAST_HP ? weakest(battle, was) : was;
        CHECK(is(command, "mist_call") == (was->mist && was->called_in != battle->round),
              "%s, %s, round %d: %s, the mist is %s, the last call in round %d", name, when, battle->round,
              action_of(command), was->mist ? "at his jaws" : "gone", was->called_in);
        CHECK(!is(command, "mist_call") || others < 2, "%s, %s: calls a third shade", name, when);
        CHECK(!is(command, "mist_balm") || picker == ENEMY_ITSELF || picker == ENEMY_LEAST_HP,
              "%s, %s: a Mist Balm for picker %d", name, when, picker);
        CHECK(!is(command, "mist_balm") || healed->hp * 100LL / healed->kind->hp <= 50,
              "%s, %s: heals enemy %d with %d of %d HP, itself at %d of %d", name, when, healed->kind->id, healed->hp,
              healed->kind->hp, was->hp, was->kind->hp);
        CHECK(!is(command, "mist_balm") || was->balmed_in == 0 || battle->round - was->balmed_in >= 2,
              "%s, %s, round %d: the balm again, after round %d", name, when, battle->round, was->balmed_in);
        CHECK(!is(command, "breath_of_three") || others == 2, "%s, %s: a Breath of Three with %d shades", name, when,
              others);
        CHECK(!is(command, "crushing_coil") || picker == PARTY_HARDEST_HITTER,
              "%s, %s: a Crushing Coil for picker %d", name, when, picker);
        break;
    }
    case 56: /* a mist shade: the hush for the best caster, its jaws for the one with the fewest HP */
        CHECK(!is(command, "hushing_mist") || picker == PARTY_BEST_CASTER, "%s, %s: a Hushing Mist for picker %d",
              name, when, picker);
        CHECK(!is(command, "attack") || picker == PARTY_LEAST_HP, "%s, %s: a shade's jaws for picker %d", name, when,
              picker);
        break;
    case 57: { /* Kinryu: Golden Breath every third turn while Ginryu stands, Twin Thunder every other one alone;
                * the turns go on from before he fell */
        static const char *const both = "golden_breath", *const alone = "twin_thunder";
        CHECK(others == 0 || is(command, both) == (was->turns % 3 == 0), "%s, %s, turn %d: Kinryu's %s", name, when,
              was->turns, action_of(command));
        CHECK(others != 0 || is(command, alone) == (was->turns % 2 == 0), "%s, %s, turn %d: Kinryu, alone, and %s",
              name, when, was->turns, action_of(command));
        CHECK(!is(command, others == 0 ? both : alone), "%s, %s, turn %d: Kinryu's %s with %d beside him", name, when,
              was->turns, action_of(command), others);
        break;
    }
    case 58: { /* Ginryu: the balm for one that is wounded, never two turns running; its twin called back two turns
                * after it is first alone, once in the fight */
        const int calls = is(command, "call_of_the_twin");
        int wounded = 0;
        for (int i = 0; i < 8; i++) {
            const Fighter *other = &battle->slots[i];
            wounded |= other->kind != NULL && other->able && other->hp * 2 <= other->kind->hp;
        }
        CHECK(!is(command, "moonlit_balm") || (wounded && others > 0 && picker == ENEMY_LEAST_HP),
              "%s, %s, turn %d: the balm where %d is wounded, %d beside Ginryu", name, when, was->turns, wounded, others);
        CHECK(!is(command, "moonlit_balm") || was->healed == 0 || was->turns - was->healed >= 2,
              "%s, %s, turn %d: the balm again, after turn %d", name, when, was->turns, was->healed);
        CHECK(calls == (others == 0 && !was->called && was->turns >= was->alone + 2),
              "%s, %s, turn %d: Ginryu's %s, alone since turn %d, its twin %s back", name, when, was->turns,
              action_of(command), was->alone, was->called ? "came" : "never came");
        CHECK(is(command, "guard") == (others == 0 && !was->called && was->turns == was->alone + 1),
              "%s, %s, turn %d: Ginryu's %s, alone since turn %d", name, when, was->turns, action_of(command),
              was->alone);
        CHECK(!was->called || others != 0 || is(command, "moonlight_breath") == (was->turns % 2 == 0),
              "%s, %s, turn %d: Ginryu, alone for good, and %s", name, when, was->turns, action_of(command));
        break;
    }
    default:
        break;
    }
}

/* --------------------------------------------------------------------------- */
/* The play */

/* A round begins (skies_enemy_round_begins), and the party chooses by the ratings it finds. */
static void begin_round(lua_State *L, Battle *battle, const char *when) {
    for (int s = 0; s < 8; s++) {
        Fighter *self = &battle->slots[s];
        const SkiesEnemyAiBackend backend = {answer, battle, hp_percent, set_elements, show_part, with_status};
        char error[512] = "";
        if (self->kind == NULL || !self->able) {
            continue;
        }
        battle->acting = s;
        self->moons = self->winds = self->told = 0;
        CHECK(skies_enemy_round_play(L, self->kind->scope, &backend, error, sizeof(error)) != SKIES_AI_FAILED,
              "%s, %s: enemy %d as round %d begins: %s", battle->fight->name, when, self->kind->id, battle->round,
              error);
        if (self->kind->id == 50) { /* Utsusemi: one Moon Stone turned away, another each round */
            int now = 0, same = 0;
            for (int i = 0; i < 6; i++) {
                now += self->elements[i] == 2;
                same += self->elements[i] == 2 && self->shown[i] == 2;
            }
            CHECK(now == 1 && same == 0, "%s, %s, round %d: %d Moon Stones turned away, %d of them the last round's",
                  battle->fight->name, when, battle->round, now, same);
            CHECK(self->moons == 1 && self->elements[MOON_STONE[self->moon]] == 2,
                  "%s, %s, round %d: %d moons in the mirror, the last of them %d, whose stone counts %d",
                  battle->fight->name, when, battle->round, self->moons, self->moon,
                  self->elements[MOON_STONE[self->moon]]);
        }
        if (self->kind->id == 51) { /* Hayate: shielded while both crows stand, and the wind shows it */
            CHECK(self->winds == 1 && self->wind == (standing(battle) == 3),
                  "%s, %s, round %d: the whirlwind is %s with %d crows (said %d times)", battle->fight->name, when,
                  battle->round, self->wind ? "up" : "down", standing(battle) - 1, self->winds);
            CHECK((self->elements[1] < 10) == (standing(battle) == 3), "%s, %s, round %d: red counts %d with %d crows",
                  battle->fight->name, when, battle->round, self->elements[1], standing(battle) - 1);
        }
        if (self->kind->id == 53) { /* Shirasagi: the halo before a Lullaby, and the feathers she has left */
            const int sings = self->turns % 3 == 0 && (self->status & SILENCE) == 0;
            const int left = 7 & ~((1 << self->spent) - 1);
            CHECK(self->halo == sings && self->feathers == left && self->told == FEATHERS + 1,
                  "%s, %s, round %d, after turn %d: the halo is %s, and her feathers are 0x%X with %d used (said %d "
                  "times)",
                  battle->fight->name, when, battle->round, self->turns, self->halo ? "up" : "down", self->feathers,
                  self->spent, self->told);
        }
        if (self->kind->id == 54) { /* Raikirin: the Storm Mantle once he made it, and what he winds up to */
            const int holds = self->owed != 0 && self->owed == battle->round - 1;
            CHECK(self->mantle == self->wrapped && self->charge == holds && self->told == 2,
                  "%s, %s, round %d: the mantle is %s, made: %d; the bolt is %s, caught in round %d (said %d times)",
                  battle->fight->name, when, battle->round, self->mantle ? "on" : "off", self->wrapped,
                  self->charge ? "held" : "gone", self->owed, self->told);
            CHECK((self->elements[4] == 1) == self->wrapped && (self->elements[0] > 12) == self->wrapped,
                  "%s, %s, round %d: yellow counts %d and green %d, the mantle made: %d", battle->fight->name, when,
                  battle->round, self->elements[4], self->elements[0], self->wrapped);
        }
        if (self->kind->id == 55) { /* Kiri-orochi: mist at his jaws before a call, which comes in the third round
                                     * that begins with a shade gone, or the first with both, never two running */
            const int called = self->called_in != 0 && self->called_in == battle->round - 1;
            self->missed = standing(battle) == 3 ? 0 : (called ? 0 : self->missed) + 1;
            CHECK(self->told == 1 && self->mist == (!called && (self->missed >= 3 || standing(battle) == 1)),
                  "%s, %s, round %d: the mist is %s with %d shades, round %d with one gone, the last call in round "
                  "%d (said %d times)",
                  battle->fight->name, when, battle->round, self->mist ? "at his jaws" : "gone", standing(battle) - 1,
                  self->missed, self->called_in, self->told);
        }
        memcpy(self->shown, self->elements, sizeof(self->shown));
    }
}

static void decide(lua_State *L, Battle *battle, int slot, const char *when) {
    Fighter *self = &battle->slots[slot];
    const SkiesEnemyAiBackend backend = {answer, battle, hp_percent, set_elements, show_part, with_status};
    int command = 0, picker = 0, known = -1, result;
    char error[512] = "";
    Fighter was;

    battle->acting = slot;
    self->turns++;
    result = skies_enemy_ai_decide(L, self->kind->scope, &backend, &command, &picker, error, sizeof(error));
    CHECK(result == SKIES_AI_DECIDED, "%s, %s: enemy %d cannot decide (%d): %s", battle->fight->name, when,
          self->kind->id, result, error);
    if (result != SKIES_AI_DECIDED) {
        return;
    }
    for (int i = 0; self->kind->actions != NULL && i < MOST_ACTIONS && self->kind->actions[i] != NULL; i++) {
        known = command_of(self->kind->actions[i]) == command ? i : known;
    }
    CHECK(known >= 0, "%s: enemy %d chose %s, which its model has no motion for: the battle would stall",
          battle->fight->name, self->kind->id, action_of(command));
    if (known >= 0) {
        self->kind->tally[known]++;
    }
    CHECK(memcmp(self->shown, self->elements, sizeof(self->shown)) == 0,
          "%s, %s, round %d: enemy %d changes its ratings after the party has chosen", battle->fight->name, when,
          battle->round, self->kind->id);
    if (standing(battle) == 1 && self->alone == 0) {
        self->alone = self->turns;
    }
    was = *self;
    check_rules(battle, &was, command, picker, when);
    self->aimed = picker;
    self->called_in = is(command, "mist_call") ? battle->round : self->called_in;
    self->balmed_in = is(command, "mist_balm") ? battle->round : self->balmed_in;
    if (is(command, "thunderclap") || is(command, "heavens_lance")) {
        self->owed = 0;
    }
    self->last = command;
    self->asked = battle->round;
    self->chose_in = used_a_move(command) ? battle->round : self->chose_in;
    if (is(command, "moonlit_balm")) {
        self->healed = self->turns;
    }
    self->spent += is(command, "moon_feather");
    if (is(command, "moonlight")) {
        self->healed = self->turns;
        self->hp = self->hp + self->kind->hp / 10 > self->kind->hp ? self->kind->hp : self->hp + self->kind->hp / 10;
    }
}

static void act(Battle *battle, int slot) {
    Fighter *self = &battle->slots[slot];
    if (used_a_move(self->last)) {
        self->moved = 1;
        self->moved_in = battle->round;
    }
    if (is(self->last, "moonlit_balm") || is(self->last, "mist_balm")) {
        const int gives = is(self->last, "mist_balm") ? 1000 : 1200;
        Fighter *healed = self->aimed == ENEMY_LEAST_HP ? (Fighter *)weakest(battle, self) : self;
        healed->hp = healed->hp + gives > healed->kind->hp ? healed->kind->hp : healed->hp + gives;
    }
    if (is(self->last, "moon_feather")) {
        self->hp = self->hp + 1000 > self->kind->hp ? self->kind->hp : self->hp + 1000;
    }
    if (is(self->last, "lullaby") && roll(100) < 60) {
        battle->asleep[roll(4)] = 1;
    }
    for (int i = 0; i < 4; i++) { /* a hit wakes who sleeps, and Frost Wing hits them all */
        battle->asleep[i] &= !is(self->last, "frost_wing") && !(is(self->last, "frozen_dream") && roll(2) == 0);
    }
    if (is(self->last, "gathering_storm") || is(self->last, "drum_roll")) {
        self->owed = battle->round;
    }
    self->wrapped |= is(self->last, "storm_mantle");
    for (size_t i = 0; i < sizeof(SUMMONS) / sizeof(SUMMONS[0]); i++) {
        if (is(self->last, SUMMONS[i].move) && free_slot(battle) >= 0) {
            const int brings = skies_enemy_event_row_summon_instead(255, SUMMONS[i].brings);
            const int at = free_slot(battle), turns = battle->slots[at].turns;
            CHECK(kind_of(brings) != NULL, "%s: a summon brings enemy %d, which is not the mod's", battle->fight->name,
                  brings);
            if (kind_of(brings) != NULL) {
                stand(&battle->slots[at], brings);
                battle->slots[at].hp = battle->slots[at].kind->hp * skies_enemy_event_row_summons_hp(255) / 100;
                /* its script's count of its turns outlives a fall, and the stand-in's must with it */
                battle->slots[at].turns = turns;
                self->called = 1;
                memcpy(battle->slots[at].shown, battle->slots[at].elements, sizeof(battle->slots[at].shown));
            }
        }
    }
}

/* One battle of at most `most` rounds. Some rounds an enemy is asleep and is not asked, and some
 * it falls asleep between its choice and its turn; with `party_first` none is asked in the
 * first (a crew special gives the party that round alone). From the round `silence` on, if it
 * is not 0, those who can be silenced are (of the copies' sources only 131 and 100 can, and Shirasagi
 * by her own stats).
 * Returns whether the enemies all fell. */
static int play(lua_State *L, Battle *battle, int most, int party_first, int silence, const char *when) {
    for (battle->round = 1; battle->round <= most && standing(battle) > 0; battle->round++) {
        int asked[8] = {0};
        for (int s = 0; s < 8; s++) {
            Fighter *self = &battle->slots[s];
            if (silence != 0 && battle->round >= silence && self->kind != NULL &&
                (self->kind->source == 131 || self->kind->source == 100 || self->kind->id == 53)) {
                self->status |= SILENCE;
            }
        }
        begin_round(L, battle, when);
        for (int s = 0; s < 8; s++) {
            const Fighter *self = &battle->slots[s];
            asked[s] = self->kind != NULL && self->able && !(party_first && battle->round == 1) && roll(100) >= 8;
            if (asked[s]) {
                decide(L, battle, s, when);
            }
        }
        for (int s = 0; s < 8; s++) {
            battle->slots[s].moved = 0; /* cleared once every enemy has chosen */
        }
        for (int s = 0; s < 8; s++) {
            Fighter *target = &battle->slots[roll(3)];
            battle->asleep[s % 4] &= roll(100) >= 10; /* cured, or struck by another */
            if (target->kind != NULL && target->able) {
                const int helper = target->kind->id == 52 || target->kind->id == 56;
                target->hp -= roll(target->kind->hp / (helper ? 2 : 24) + 1);
                target->able = target->hp > 0;
            }
            if (asked[s] && battle->slots[s].able && roll(100) >= 8) {
                act(battle, s);
            }
        }
    }
    return standing(battle) == 0;
}

/* One battle as --live-battles plays it (docs/live-battles.md, live_battle.c). The bell runs the
 * upkeep and round_begins, then clears the mark of a move used (battle_round_begin), before anyone
 * acts. An enemy chooses whenever its readiness fills, here up to three times between two bells,
 * and winds up: its action comes later, perhaps just after the next bell, and until then it is not
 * asked again. A guard has no action to wait for. */
static void play_live(lua_State *L, Battle *battle, int most) {
    int winding[8] = {0};

    for (battle->round = 1; battle->round <= most && standing(battle) > 0; battle->round++) {
        begin_round(L, battle, "live");
        for (int s = 0; s < 8; s++) {
            battle->slots[s].moved = 0;
        }
        for (int turn = 0; turn < 24; turn++) {
            const int s = turn % 8;
            Fighter *self = &battle->slots[s], *target = &battle->slots[roll(3)];
            battle->asleep[s % 4] &= roll(100) >= 4;
            if (target->kind != NULL && target->able) {
                const int helper = target->kind->id == 52 || target->kind->id == 56;
                target->hp -= roll(target->kind->hp / (helper ? 14 : 64) + 1);
                target->able = target->hp > 0;
            }
            if (self->kind == NULL || !self->able) {
                winding[s] = 0;
                continue;
            }
            if (!winding[s] && roll(100) < 60) {
                decide(L, battle, s, "live");
                winding[s] = !is(self->last, "guard");
            }
            if (winding[s] && (self->asked < battle->round || roll(100) < 50)) { /* what the bell held, first */
                winding[s] = 0;
                if (roll(100) >= 8) { /* or it has fallen asleep */
                    act(battle, s);
                }
            }
        }
    }
}

/* Twice what covers every mix of the lengths, levels and openings below, and live battles enough
 * for the turns of events a rule could miss. */
enum { BATTLES = 90, LIVE_BATTLES = 360 };

static void test_play(lua_State *L) {
    for (int f = 0; f < FIGHT_COUNT; f++) {
        int won = 0, enough = 1;
        for (int n = 0; n < BATTLES; n++) {
            Battle battle;
            char when[64];
            /* A battle that ends anywhere (the party lost), then one from the start, in the same
             * session: nothing of the first may be left in the second. */
            if (!begin(L, &battle, &FIGHTS[f], 36 + n % 30)) {
                enough = 0;
                break;
            }
            play(L, &battle, 1 + n % 9, n % 5 == 0, 0, "a battle that was lost");
            begin(L, &battle, &FIGHTS[f], 36 + n % 30);
            snprintf(when, sizeof(when), "the next battle%s", n % 2 != 0 ? ", the party alone in round 1" : "");
            won += play(L, &battle, 120, n % 2 != 0, n % 3 == 0 ? 1 + n % 14 : 0, when);
        }
        CHECK(!enough || won > BATTLES * 3 / 4, "%s: the stand-in party won %d of %d: the battles say little",
              FIGHTS[f].name, won, BATTLES);
        for (int n = 0; n < LIVE_BATTLES && enough; n++) {
            Battle battle;
            begin(L, &battle, &FIGHTS[f], 36 + n % 30);
            play_live(L, &battle, 60);
        }
    }
    for (int k = 0; k < KIND_COUNT; k++) {
        if (verbose && kinds[k].actions != NULL) {
            printf("  enemy %d (a copy of %d):", kinds[k].id, kinds[k].source);
        }
        for (int i = 0; kinds[k].actions != NULL && i < MOST_ACTIONS && kinds[k].actions[i] != NULL; i++) {
            if (verbose) {
                printf(" %s %d", kinds[k].actions[i], kinds[k].tally[i]);
            }
            CHECK(kinds[k].tally[i] > 0 || skies_enemy_event_addition_model(kinds[k].id) == 0,
                  "enemy %d never did %s: its rules were not tried",
                  kinds[k].id, kinds[k].actions[i]);
        }
        if (verbose) {
            printf("\n");
        }
    }
}

/* A move of its own that an enemy's script may choose needs a record of its number in the enemy's
 * action records, or the battle waits for ever for a motion that never starts. */
static void test_bodies(void) {
    for (int i = 0; i < BODY_COUNT; i++) {
        char path[1300];
        char *records;
        snprintf(path, sizeof(path), "%s/effects/bchara/mg%d_std.lua", SKIES_PAGODA_MOD, BODIES[i].model);
        records = read_file(path);
        CHECK(records != NULL, "enemy %d's action records, %s, cannot be read", BODIES[i].id, path);
        for (int k = 0; records != NULL && k < MOST_ACTIONS && BODIES[i].actions[k] != NULL; k++) {
            const int number = command_of(BODIES[i].actions[k]);
            char value[16];
            int found = number > SPELL; /* attack and guard: every fighter has them (mod_fighters_tests.c) */
            snprintf(value, sizeof(value), ", %d)", number);
            for (const char *at = strstr(records, "act(0x1D,"); at != NULL && !found; at = strstr(at + 1, "act(0x1D,")) {
                const char *end = strchr(at, '\n'), *named = strstr(at, value);
                found = named != NULL && (end == NULL || named < end);
            }
            CHECK(found, "enemy %d's %s has no action record in %s", BODIES[i].id, BODIES[i].actions[k], path);
        }
        free(records);
    }
}

/* enemies.lua's own number for a part it shows. */
static int part_named(const char *name) {
    char *enemies = read_file(SKIES_PAGODA_MOD "/enemies.lua"), line[64];
    const char *at;
    int number = -1;
    snprintf(line, sizeof(line), "\nlocal %s = ", name);
    at = enemies != NULL ? strstr(enemies, line) : NULL;
    CHECK(at != NULL && sscanf(at + strlen(line), "%d", &number) == 1, "enemies.lua says no %s", name);
    free(enemies);
    return number;
}

/* The mod's own summon moves bring in its tables the enemy that SUMMONS says, which the stand-in battle goes by. */
static void test_summons(lua_State *L) {
    static const char *const tables[] = {SKIES_PAGODA_MOD "/tables/twin_dragons.lua",
                                         SKIES_PAGODA_MOD "/tables/guardians.lua"};
    int found = 0, own = 0;
    for (size_t i = 0; i < sizeof(SUMMONS) / sizeof(SUMMONS[0]); i++) {
        own += command_of(SUMMONS[i].move) >= OWN_MOVES[0].number;
    }
    for (size_t t = 0; t < sizeof(tables) / sizeof(tables[0]); t++) {
        if (luaL_loadfile(L, tables[t]) != LUA_OK || lua_pcall(L, 0, 1, 0) != LUA_OK) {
            CHECK(0, "%s does not run: %s", tables[t], lua_tostring(L, -1));
            lua_pop(L, 1);
            continue;
        }
        lua_getfield(L, -1, "moves");
        for (size_t i = 0; i < sizeof(SUMMONS) / sizeof(SUMMONS[0]); i++) {
            if (lua_geti(L, -1, command_of(SUMMONS[i].move)) == LUA_TTABLE) {
                lua_getfield(L, -1, "effect");
                lua_getfield(L, -2, "value_18");
                CHECK(lua_tointeger(L, -2) == 0x2B && lua_tointeger(L, -1) == SUMMONS[i].brings,
                      "%s has the effect 0x%X and brings %d, not %d", SUMMONS[i].move, (int)lua_tointeger(L, -2),
                      (int)lua_tointeger(L, -1), SUMMONS[i].brings);
                lua_pop(L, 2);
                found++;
            }
            lua_pop(L, 1);
        }
        lua_pop(L, 2);
    }
    CHECK(found == own, "the mod's tables have %d of its %d summon moves", found, own);
}

/* Utsusemi's six beams have the colours of the six moons, in the order of the mirror: what she turns away is
 * what she gives back. */
static void test_moons(lua_State *L) {
    if (luaL_loadfile(L, SKIES_PAGODA_MOD "/tables/guardians.lua") != LUA_OK || lua_pcall(L, 0, 1, 0) != LUA_OK) {
        CHECK(0, "tables/guardians.lua does not run: %s", lua_tostring(L, -1));
        lua_pop(L, 1);
        return;
    }
    lua_getfield(L, -1, "moves");
    for (int i = 0; i < MOONS; i++) {
        lua_geti(L, -1, FIRST_BEAM + i);
        lua_getfield(L, -1, "value_1c");
        CHECK(lua_tointeger(L, -1) == MOON_STONE[i], "%s has the element %d, not %d", action_of(FIRST_BEAM + i),
              (int)lua_tointeger(L, -1), MOON_STONE[i]);
        lua_pop(L, 2);
    }
    lua_pop(L, 2);
}

/* --------------------------------------------------------------------------- */
/* The numbers */

static int floor_of(int id) { return id <= 50 ? 1 : id <= 53 ? 2 : id <= 56 ? 3 : 4; }

static void test_numbers(lua_State *L) {
    static unsigned char now[KIND_COUNT][SKIES_ENEMY_RECORD_SIZE], before[KIND_COUNT][SKIES_ENEMY_RECORD_SIZE];
    for (story_level = 1; story_level <= 99; story_level++) {
        load_records(L, now);
        for (int k = 0; k < KIND_COUNT; k++) {
            const unsigned char *r = now[k];
            const int id = kinds[k].id, hp = get32(r + 0x24);
            const int exp = r[0x1E] << 8 | r[0x1F], gold = r[0x20] << 8 | r[0x21];
            /* The pickers of the most and the least HP look no further than 99,999. */
            CHECK(hp > 0 && hp < 99999, "enemy %d at level %d: %d HP", id, story_level, hp);
            /* An enemy pays each time it falls: the crow, the shade and Kinryu, who can be called back, pay
             * nothing. */
            CHECK((id == 52 || id == 56 || id == 57) ? exp == 0 && gold == 0 : exp > 0 && gold > 0,
                  "enemy %d at level %d gives %d experience, %d gold", id, story_level, exp, gold);
            /* Eternum fells whoever has a death rating at all, whatever its HP (statuses 1 and 2 are
             * death and stone): no guardian and no dragon may have one. */
            for (int status = 0; status < 16; status++) {
                const int own = id == 53 && status == 5 ? 10 /* silence, which stops her song */
                                : id != 52 && id != 56 && (status == 1 || status == 2) ? 0 : 5;
                CHECK(get16(r + 0x38 + 2 * status) == own, "enemy %d's rating for status %d is %d, not %d", id, status,
                      get16(r + 0x38 + 2 * status), own);
            }
            CHECK(r[0x17] <= 5, "enemy %d's Moon Stone is %d", id, r[0x17]);
            for (int i = 0; i < 6; i++) {
                const int rating = get16(r + 0x2C + 2 * i);
                CHECK(rating >= 1 && rating <= 20, "enemy %d's rating %d is %d", id, i, rating);
            }
            for (int i = 0; i < 10; i++) { /* power to quick, then attack to dodge */
                CHECK(get16(r + 0x5C + 2 * i) > 0, "enemy %d at level %d: stat %d is %d", id, story_level, i,
                      get16(r + 0x5C + 2 * i));
                CHECK(story_level == 1 || get16(r + 0x5C + 2 * i) >= get16(before[k] + 0x5C + 2 * i),
                      "enemy %d's stat %d falls at level %d", id, i, story_level);
            }
            CHECK(story_level == 1 || hp >= get32(before[k] + 0x24), "enemy %d's HP fall at level %d", id, story_level);
            /* Each floor is a step up from the one below, however strong the party comes. */
            for (int other = 0; other < KIND_COUNT; other++) {
                const int up = floor_of(id) - floor_of(kinds[other].id), level = get16(r + 0x5C);
                CHECK(up <= 0 || level > get16(now[other] + 0x5C) || level == 99,
                      "at level %d enemy %d, %d floors above %d, is level %d, no higher", story_level, id, up,
                      kinds[other].id, level);
            }
        }
        memcpy(before, now, sizeof(before));
    }
    /* A test save's flag 0xD3F keeps every fighter at its floor's own level, however strong the party is. */
    story_practice = 1;
    for (story_level = 1; story_level <= 99; story_level += 49) {
        load_records(L, now);
        for (int k = 0; k < KIND_COUNT; k++) {
            CHECK(get16(now[k] + 0x5C) == 34 + 2 * floor_of(kinds[k].id),
                  "enemy %d is level %d in a test save with a party of level %d", kinds[k].id, get16(now[k] + 0x5C),
                  story_level);
        }
    }
    story_practice = 0;
}

/* --------------------------------------------------------------------------- */

static void capture(int level, const char *message) {
    (void)level;
    if (strlen(reports) + strlen(message) + 2 < sizeof(reports)) {
        strcat(reports, message);
        strcat(reports, "\n");
    }
}

static void row_warning(const char *message) { CHECK(0, "a row's function: %s", message); }

int main(int argc, char **argv) {
    const char *dir = SKIES_PAGODA_TEST_OUT;
    lua_State *L;

    verbose = argc > 1 && strcmp(argv[1], "-v") == 0;
    skies_script_set_reporter(capture);
    skies_enemy_tables_warn = row_warning;
    skies_enemy_game_set(&story);
    layout = skies_tables_layout("enemy");
    make_epevent();
    CHECK(layout != NULL && skies_enemy_block_find(SKIES_ENEMY_EVENTS, epevent, sizeof(epevent), &rows) &&
              rows.count == ROWS,
          "the made-up epevent");
    CHECK(failures == 0 && make_folder(dir) && write_epevent(dir), "cannot write the made-up disc and the mod under %s",
          dir);
    L = skies_script_open(dir);
    if (failures == 0 && L != NULL) {
        skies_enemy_api_install(L);
        skies_tables_install_constants(L, NULL);
        skies_enemy_scripts_load_with_mods(L, dir);
        CHECK(strstr(reports, "1 mods, 11 patches") != NULL, "the mod does not load whole: %s", reports);
    }
    if (failures == 0) {
        test_bodies();
        first_moon = part_named("FIRST_MOON");
        wind_part = part_named("WIND");
        first_feather = part_named("FIRST_FEATHER");
        halo_part = part_named("HALO");
        mantle_part = part_named("MANTLE");
        charge_part = part_named("CHARGE");
        mist_part = part_named("MIST");
        test_moons(L);
        test_summons(L);
        test_numbers(L);
        test_play(L);
    }
    skies_script_close(L);
    if (failures != 0) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("the pagoda's seven fights passed\n");
    return 0;
}
