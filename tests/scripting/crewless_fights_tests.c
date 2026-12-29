/*
 * The Crewless Ship's seven fights (assets/mods/crewless_ship/enemies.lua, docs/crewless-ship.md), loaded as the
 * game loads the bundled mod and played out, thousands of rounds of each, on a stand-in battle:
 *
 *   - story rows 256 to 262 name only enemies the mod adds, stand everyone inside the board, and are asked for
 *     on their own stage by the mod's events;
 *   - at every party level and with any of the six lanterns won the stats are whole, in range and never fall as
 *     the party grows or as more lanterns are won; flag 0xC7F keeps a fight at its own level;
 *   - the moves of tables/crew.lua are what enemies.lua takes them for, and each has its action record;
 *   - no decision fails, and no fighter chooses anything but its own moves, attack and guard;
 *   - each fighter keeps the rules its comments promise, in a first battle and in one that follows a lost one;
 *   - it keeps them under --live-battles too, where a round is the time between two bells and an enemy may choose
 *     more than once in it, or not at all. There a "turn" is what the script can count, so a rule stated in rounds
 *     is held in turns, and -v says how few rounds apart the moves came;
 *   - none changes its ratings once the party has chosen by them.
 *
 * Nothing here comes from a disc. The story-battle file is made up (the enemies the mod copies, each a record of
 * zeros but for a number). tools/checks.sh builds and runs it under the units-only preset:
 *
 *     cmake --build --preset units-only --target crewless_fights_tests
 *     build/units-only/crewless_fights_tests [-v]
 *
 * -v prints what each enemy did, counted, and what came of the play.
 */

#include "fight_harness.h"

/* --------------------------------------------------------------------------- */
/* The crew */

enum { ATTACK = 0x226, GUARD = 0x227 };

enum {
    LIGHT_THE_FUSE = 348, LONG_FUSE, POWDER_TOSS, STEW, HOT_LADLE, SECOND_HELPING, EIGHT_BELLS, SUNGLINT,
    BEDSIDE_MANNER, THE_OPERATION, COLD_COMPRESS, OVERDRIVE_1, OVERDRIVE_2, OVERDRIVE_3, FULL_STEAM, NOT_A_WORD,
    QUIET_MENDING, DEAD_RECKONING, LANTERN_BLADE, ALL_HANDS = 372, THE_LIGHT_DIMS, LAST_LIGHT,
    FIRST_MOVE = LIGHT_THE_FUSE, LAST_MOVE = LAST_LIGHT
};

static const char *const MOVE_NAMES[LAST_MOVE - FIRST_MOVE + 1] = {
    "light_the_fuse", "long_fuse", "powder_toss", "stew", "hot_ladle", "second_helping", "eight_bells", "sunglint",
    "bedside_manner", "the_operation", "cold_compress", "overdrive_1", "overdrive_2", "overdrive_3", "full_steam",
    "not_a_word", "quiet_mending", "dead_reckoning", "blade_red", "blade_green", "blade_blue", "blade_purple",
    "blade_yellow", "blade_silver", "all_hands", "light_dims", "last_light"};

enum { MOLL = 25, TEAGUE, ANSA, CROW, HALE, VOSS, HUSH, BLACKWICK = 33, DECKHAND };

/* Ratings, and Moon Stones, green first. */
enum { GREEN, RED, PURPLE, BLUE, YELLOW, SILVER, COLOURS, NONE = -1 };

#define MOST_ACTIONS 11
static const struct Crew {
    int id, model, flags, source;
    int stone, weak, resists; /* its Moon Stone, the one rating above 10 and the one below it */
    const char *name;
    int actions[MOST_ACTIONS];
} CREW[] = {
    {MOLL, 310, 0x8A4, 218, RED, BLUE, RED, "Moll", {ATTACK, LIGHT_THE_FUSE, LONG_FUSE, POWDER_TOSS}},
    {TEAGUE, 311, 0x8A4, 208, GREEN, PURPLE, GREEN, "Teague", {ATTACK, STEW, HOT_LADLE, SECOND_HELPING}},
    {ANSA, 312, 0x8A4, 178, BLUE, YELLOW, BLUE, "Ansa", {ATTACK, EIGHT_BELLS, SUNGLINT}},
    {CROW, 313, 0x865, 248, BLUE, YELLOW, BLUE, "crow", {ATTACK, GUARD}},
    {HALE, 314, 0x8A4, 228, PURPLE, RED, PURPLE, "Hale",
     {ATTACK, BEDSIDE_MANNER, THE_OPERATION, COLD_COMPRESS}},
    {VOSS, 315, 0x8A4, 193, YELLOW, GREEN, YELLOW, "Voss",
     {ATTACK, GUARD, OVERDRIVE_1, OVERDRIVE_2, OVERDRIVE_3, FULL_STEAM}},
    {HUSH, 316, 0x8A4, 188, SILVER, SILVER, NONE, "Hush", {ATTACK, NOT_A_WORD, QUIET_MENDING, DEAD_RECKONING}},
    {BLACKWICK, 317, 0x8A4, 114, SILVER, BLUE, RED, "Blackwick", /* round 1: the red lantern's ratings */
     {ATTACK, LANTERN_BLADE, LANTERN_BLADE + 1, LANTERN_BLADE + 2, LANTERN_BLADE + 3, LANTERN_BLADE + 4,
      LANTERN_BLADE + 5, ALL_HANDS, THE_LIGHT_DIMS, LAST_LIGHT}},
    {DECKHAND, 318, 0x8A4, 248, SILVER, SILVER, NONE, "deckhand", {ATTACK, GUARD}},
};
enum { KIND_COUNT = sizeof(CREW) / sizeof(CREW[0]) };

static const int SOURCES[] = {218, 208, 178, 248, 228, 193, 188, 114};
enum { SOURCE_COUNT = sizeof(SOURCES) / sizeof(SOURCES[0]) };

/* Whose lantern each light of the captain's is, in the order the lanterns were won. */
static const int LIGHT_OWNER[COLOURS] = {MOLL, TEAGUE, ANSA, HALE, VOSS, HUSH};

/* The moves a fighter's comment says how often it makes, and the fewest turns between two: below half of its
 * HP where it says that changes. */
static const struct {
    int move, apart, apart_below_half;
} SPACED[] = {{LIGHT_THE_FUSE, 4, 2}, {STEW, 5, 4},           {SECOND_HELPING, 4, 4}, {BEDSIDE_MANNER, 3, 2},
              {NOT_A_WORD, 3, 3},     {QUIET_MENDING, 4, 4},  {DEAD_RECKONING, 4, 4}, {ALL_HANDS, 5, 5},
              {THE_LIGHT_DIMS, 5, 5}};

/* The fights: the row, its stage, who stands where, and the events that ask for it. */
enum { FIRST_ROW = 256, FIGHT_COUNT = 7 };
static const struct Fight {
    const char *name;
    int row, stage, fills_fallen;
    struct {
        int id, x, y;
    } enemies[3];
    const char *events[2];
} FIGHTS[FIGHT_COUNT] = {
    {"Cinder Moll", 256, 110, 0, {{MOLL, 5, 2}}, {"events/add/me008b.lua"}},
    {"Mossy Teague", 257, 30, 0, {{TEAGUE, 5, 2}}, {"events/add/me010a.lua"}},
    {"High Ansa", 258, 28, 1, {{ANSA, 5, 2}, {CROW, 2, 3}, {CROW, 8, 3}}, {"events/add/me121a.lua"}},
    {"Doc Hale", 259, 43, 0, {{HALE, 5, 2}}, {"events/add/me123a.lua"}},
    {"Copper Voss", 260, 130, 0, {{VOSS, 5, 2}}, {"events/add/me018b.lua"}},
    {"Mother Hush", 261, 6, 0, {{HUSH, 5, 2}}, {"events/add/me103a.lua", "events/add/me131a.lua"}},
    {"the captain", 262, 201, 1, {{BLACKWICK, 5, 2}, {DECKHAND, 2, 3}, {DECKHAND, 8, 3}}, {"events/me363a.lua"}},
};
static const int PARTY_PLACES[4][2] = {{4, 8}, {6, 8}, {3, 7}, {7, 7}};

static const struct Crew *crew_of(int id) {
    for (int i = 0; i < KIND_COUNT; i++) {
        if (CREW[i].id == id) {
            return &CREW[i];
        }
    }
    return NULL;
}

static const char *action_of(int command) {
    static char unknown[32];
    if (command == ATTACK || command == GUARD) {
        return command == ATTACK ? "attack" : "guard";
    }
    if (command >= FIRST_MOVE && command <= LAST_MOVE) {
        return MOVE_NAMES[command - FIRST_MOVE];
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

static unsigned char *source_record(int source) {
    for (int i = 0; i < SOURCE_COUNT; i++) {
        if (SOURCES[i] == source) {
            return epevent + RECORDS_AT + i * SKIES_ENEMY_RECORD_SIZE;
        }
    }
    return NULL;
}

static void make_epevent(void) {
    memset(epevent, 0xFF, sizeof(epevent));
    for (int i = 0; i < SOURCE_COUNT; i++) {
        unsigned char *record = epevent + RECORDS_AT + i * SKIES_ENEMY_RECORD_SIZE;
        put32(epevent + i * 8, (uint32_t)SOURCES[i]);
        put32(epevent + i * 8 + 4, (uint32_t)(record - epevent));
        memset(record, 0, SKIES_ENEMY_RECORD_SIZE);
        record[0x1D] = (unsigned char)SOURCES[i]; /* its rank: no two records alike */
        for (int status = 0; status < 16; status++) {
            record[0x39 + 2 * status] = 5; /* each status can take hold of it */
        }
    }
    for (int row = 0; row < ROWS; row++) {
        memset(epevent + ROWS_AT + row * ROW_SIZE, 0, 4);
    }
}

/* The model parts enemies.lua shows, by its own numbers: Moll's spark, the first of Voss's three lamps, and the
 * first of the captain's six blades and six lanterns. -1 where the file says nil: then it shows none. */
static int spark_part, lamp_part, blade_part, lantern_part;
enum { LAMP_COUNT = 3 };

static int part_named(const char *text, const char *name) {
    char line[64];
    const char *at;
    int number = -1;
    snprintf(line, sizeof(line), "\nlocal %s = ", name);
    at = text != NULL ? strstr(text, line) : NULL;
    CHECK(at != NULL && (sscanf(at + strlen(line), "%d", &number) == 1 || strncmp(at + strlen(line), "nil", 3) == 0),
          "enemies.lua says no %s", name);
    return number;
}

/* <dir>/retail as an extraction would write it, and the bundled mod turned on beside it. */
static int make_folder(const char *dir) {
    static char text[1 << 20];
    static const char *const none[] = {NULL};
    char *lua = skies_enemy_block_to_lua(&rows, epevent);
    char *mod = read_file(SKIES_CREW_MOD "/enemies.lua"), *about = read_file(SKIES_CREW_MOD "/mod.txt");
    size_t used = 0;
    int ok = lua != NULL && mod != NULL;

    if (ok) {
        used = (size_t)snprintf(text, sizeof(text), "%s", lua);
        spark_part = part_named(mod, "SPARK");
        lamp_part = part_named(mod, "LAMP");
        blade_part = part_named(mod, "BLADE");
        lantern_part = part_named(mod, "LANTERN");
    }
    for (int i = 0; i < SOURCE_COUNT && ok && used < sizeof(text); i++) {
        used += (size_t)snprintf(text + used, sizeof(text) - used,
                                 "enemy { source = { id = %d, program = %d, record = 0x%016llX },\n"
                                 "  stats = { rank = %d }, ai = function() return guard() end }\n",
                                 SOURCES[i], 0x7000 + i,
                                 (unsigned long long)skies_enemy_record_fingerprint(source_record(SOURCES[i])),
                                 SOURCES[i]);
    }
    ok &= used < sizeof(text) && write_file(dir, "retail/battle", "epevent.lua", text);
    ok &= write_names(dir, "moves.lua", none) && write_names(dir, "spells.lua", none);
    ok &= write_file(dir, "mods/crewless_ship", "enemies.lua", mod);
    ok &= write_file(dir, "mods/crewless_ship", "mod.txt", about);
    ok &= write_file(dir, "mods", "load_order.txt", "crewless_ship\n");
    free(lua);
    free(mod);
    free(about);
    return ok;
}

/* --------------------------------------------------------------------------- */
/* The stand-in battle */

/* The story the mod reads: the lanterns won (flags 0xC40 to 0xC45), the practice flag and the party. */
static int story_lanterns, story_level = 40, story_practice;
static int story_reads_flag(int number) {
    if (number >= 0xC40 && number < 0xC46) {
        return (story_lanterns >> (number - 0xC40)) & 1;
    }
    return number == 0xC7F && story_practice;
}
static int story_reads_byte(int index) { return index * 0; }
static int story_reads_level(int member) { return member < 4 ? story_level : 1; }
static int story_reads_party(int slot) { return slot < 4 ? slot : -1; }
static const SkiesEnemyGame story = {story_reads_flag, story_reads_byte, story_reads_level, story_reads_party};

/* One of the nine enemies as the last battle loaded it, and what it did over a pass. */
typedef struct Kind {
    int hp, elements[COLOURS], stone, tally[MOST_ACTIONS];
    int live_apart[LAST_MOVE - FIRST_MOVE + 1]; /* live: the fewest rounds between two of a move, 0 for never twice */
} Kind;
static Kind kinds[KIND_COUNT];
static uint64_t scopes[KIND_COUNT];

typedef struct Fighter {
    int id; /* 0: an empty slot */
    Kind *kind;
    uint64_t scope;
    int hp, able;
    int moved;    /* the round's mark: used an enemy move since the marks were cleared */
    int moved_in; /* the round its last enemy move was carried out in, 0 for none */
    int chose_in; /* and the round it last chose one in */
    int turns;    /* how many turns of its own it has had in this battle, as its script can count them */
    int last, aimed; /* what it chose last, and for whom (a picker) */
    int asked;    /* the round it was last asked in */
    int count[LAST_MOVE - FIRST_MOVE + 1], at_turn[LAST_MOVE - FIRST_MOVE + 1], at_round[LAST_MOVE - FIRST_MOVE + 1];
    int owed;     /* the round its wind-up was carried out in, 0 once the blow is chosen */
    int patient;  /* Hale: the round of a Bedside Manner not followed up yet, 0 for none */
    int lamps;    /* Voss: Overdrives carried out since Full Steam, */
    int steamed;  /* the round Full Steam came in, */
    int rests;    /* and whether he rests in this one */
    int bells_in; /* Ansa: the round her last Eight Bells was rung in */
    uint64_t parts[2]; /* which parts of its model are shown, */
    int told;          /* and how often it said so this round */
    int elements[COLOURS], shown[COLOURS];
} Fighter;

typedef struct Battle {
    const struct Fight *fight;
    Fighter slots[8]; /* the game's slots 4 to 11 */
    int round, acting;
    int asleep[4], silent[4]; /* the party, whose four always stand; the last is the best caster */
} Battle;

/* What the battles came to, so that a rule nobody put to the test is found. */
static struct {
    int fuse_put_out, late_operation, rang_alone, waited, mends[2], rested, no_rest;
    int rounds[FIGHT_COUNT];
} seen_in_play;

static int standing(const Battle *battle) {
    int count = 0;
    for (int i = 0; i < 8; i++) {
        count += battle->slots[i].id != 0 && battle->slots[i].able;
    }
    return count;
}

static int free_slot(const Battle *battle) {
    for (int i = 0; i < 8; i++) {
        if (battle->slots[i].id == 0 ||
            (!battle->slots[i].able && skies_enemy_event_row_fills_fallen(battle->fight->row))) {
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
    Fighter *self = &battle->slots[battle->acting];
    CHECK(self->id == BLACKWICK, "enemy %d changes its ratings", self->id);
    memcpy(self->elements, ratings, sizeof(self->elements));
}

static int count_of(const int party[4]) { return party[0] + party[1] + party[2] + party[3]; }

static int with_status(void *context, unsigned int bits) {
    const Battle *battle = context;
    CHECK(bits == ASLEEP || bits == SILENCE, "the stand-in party has no status 0x%X: give it one", bits);
    return count_of(bits == ASLEEP ? battle->asleep : battle->silent);
}

static int part_shown(const Fighter *self, int number) { return (int)(self->parts[number / 64] >> (number % 64)) & 1; }

/* Whether `number` is one of the `count` parts from `first` on. */
static int among(int number, int first, int count) { return first >= 0 && number >= first && number < first + count; }

static void show_part(void *context, int number, int shown) {
    Battle *battle = context;
    Fighter *self = &battle->slots[battle->acting];
    const int known = (self->id == MOLL && number == spark_part) ||
                      (self->id == VOSS && among(number, lamp_part, LAMP_COUNT)) ||
                      (self->id == BLACKWICK &&
                       (among(number, blade_part, COLOURS) || among(number, lantern_part, COLOURS)));
    CHECK(known && number >= 0 && number < 128, "enemy %d shows or hides the part %d of its model", self->id, number);
    if (known && number >= 0 && number < 128) {
        const uint64_t bit = 1ull << (number % 64);
        self->parts[number / 64] = shown ? self->parts[number / 64] | bit : self->parts[number / 64] & ~bit;
        self->told++;
    }
}

static void stand(Fighter *slot, int id) {
    const struct Crew *one = crew_of(id);
    memset(slot, 0, sizeof(*slot));
    if (one != NULL) {
        slot->id = id;
        slot->kind = &kinds[one - CREW];
        slot->scope = scopes[one - CREW];
        slot->able = 1;
        slot->hp = slot->kind->hp;
        memcpy(slot->elements, slot->kind->elements, sizeof(slot->elements));
        memcpy(slot->shown, slot->elements, sizeof(slot->shown));
    }
}

/* Every added enemy's record, written as each load of epevent.evp writes it, into CREW's order. */
static void load_records(lua_State *L, unsigned char loaded[KIND_COUNT][SKIES_ENEMY_RECORD_SIZE]) {
    int pairs[32][2];
    int count = skies_enemy_event_additions(pairs, 32);
    CHECK(count == KIND_COUNT, "the mod adds %d enemies, not %d: %s", count, KIND_COUNT, reports);
    for (int i = 0; i < count && i < KIND_COUNT; i++) {
        const struct Crew *one = crew_of(pairs[i][0]);
        const uint64_t place = skies_enemy_added_place(pairs[i][0]);
        const char *where = NULL;
        unsigned char *record;
        char error[512] = "";
        uint64_t fingerprint;
        Kind *kind;
        CHECK(one != NULL && one->source == pairs[i][1], "the mod adds enemy %d as a copy of %d", pairs[i][0],
              pairs[i][1]);
        if (one == NULL || source_record(pairs[i][1]) == NULL) {
            continue;
        }
        record = loaded[one - CREW];
        kind = &kinds[one - CREW];
        memcpy(record, source_record(pairs[i][1]), SKIES_ENEMY_RECORD_SIZE);
        fingerprint = skies_enemy_record_fingerprint(record);
        CHECK(skies_enemy_stats_write(L, layout, record, SKIES_ENEMY_IN_EVENTS, place, &where, error, sizeof(error)) ==
                  1,
              "enemy %d's stats: %s", pairs[i][0], error);
        CHECK(skies_enemy_event_addition_model(one->id) == one->model, "enemy %d wears model %d, not %d", one->id,
              skies_enemy_event_addition_model(one->id), one->model);
        CHECK(record[0x15] == 1 && record[0x16] == 1 && get16(record + 0x1A) == one->flags,
              "enemy %d is %d by %d squares with flags 0x%X", one->id, record[0x15], record[0x16],
              get16(record + 0x1A));
        scopes[one - CREW] = skies_enemy_record_scope_at(fingerprint, SKIES_ENEMY_IN_EVENTS, place);
        kind->hp = get32(record + 0x24);
        kind->stone = record[0x17];
        for (int k = 0; k < COLOURS; k++) {
            kind->elements[k] = get16(record + 0x2C + 2 * k);
        }
    }
}

/* --------------------------------------------------------------------------- */
/* The rows */

static void take_place(const struct Fight *fight, int id, int x, int y, unsigned char taken[10][10]) {
    CHECK(x >= 1 && y >= 1 && x <= 9 && y <= 9, "%s: %d stands at %d, %d: off the board", fight->name, id, x, y);
    if (x >= 0 && y >= 0 && x < 10 && y < 10) {
        CHECK(!taken[x][y], "%s: %d at %d, %d stands on %d", fight->name, id, x, y, taken[x][y]);
        taken[x][y] = (unsigned char)id;
    }
}

/* Story battle `fight->row` as it loads: the file's write, the row past it, and everyone in it. */
static int begin(lua_State *L, Battle *battle, const struct Fight *fight, int level) {
    static unsigned char loaded[KIND_COUNT][SKIES_ENEMY_RECORD_SIZE];
    static unsigned char file[sizeof(epevent)];
    const unsigned char *row;
    const char *where = NULL;
    char error[512] = "";
    unsigned char taken[10][10] = {{0}};
    int written = 0, named = 0, expected = 0;

    story_level = level;
    memcpy(file, epevent, sizeof(file));
    CHECK(skies_enemy_block_write(L, &rows, file, &where, error, sizeof(error)) == 1, "%s: the rows: %s", fight->name,
          error);
    CHECK(memcmp(file, epevent, sizeof(file)) == 0, "%s: the mod changes the file's own rows", fight->name);
    load_records(L, loaded);
    memset(battle, 0, sizeof(*battle));
    battle->fight = fight;
    row = skies_enemy_event_row_added(fight->row, &written);
    CHECK(row != NULL && written, "%s: nothing wrote row %d", fight->name, fight->row);
    if (row == NULL || !written) {
        return 0;
    }
    CHECK(row[0] == 12 && row[34] == 242 && row[35] == 1 && row[36] == 1,
          "%s: group %d, formation %d, events %d and %d", fight->name, row[0], row[34], row[35], row[36]);
    for (int s = 0; s < 4; s++) {
        const unsigned char *slot = row + 1 + s * 3;
        CHECK(slot[0] == 254 && slot[1] == PARTY_PLACES[s][0] && slot[2] == PARTY_PLACES[s][1],
              "%s: party slot %d is %d at %d, %d", fight->name, s, slot[0], slot[1], slot[2]);
        take_place(fight, 254, slot[1], slot[2], taken);
    }
    for (int s = 4; s < 11; s++) { /* eleven slots: the formation follows */
        const unsigned char *slot = row + 1 + s * 3;
        const int i = s - 4;
        if (slot[0] == 255) {
            continue;
        }
        CHECK(i < 3 && slot[0] == fight->enemies[i].id && slot[1] == fight->enemies[i].x &&
                  slot[2] == fight->enemies[i].y,
              "%s: slot %d holds enemy %d at %d, %d", fight->name, s, slot[0], slot[1], slot[2]);
        CHECK(crew_of(slot[0]) != NULL, "%s: slot %d names enemy %d, which the mod does not add", fight->name, s,
              slot[0]);
        take_place(fight, slot[0], slot[1], slot[2], taken);
        stand(&battle->slots[i], slot[0]);
        named++;
    }
    for (int i = 0; i < 3; i++) {
        expected += fight->enemies[i].id != 0;
    }
    CHECK(named == expected, "%s: its row names %d enemies", fight->name, named);
    for (int brings = CROW; brings <= DECKHAND; brings += DECKHAND - CROW) {
        CHECK(skies_enemy_event_row_summon_instead(fight->row, brings) == brings, "%s: a summon of %d brings %d",
              fight->name, brings, skies_enemy_event_row_summon_instead(fight->row, brings));
    }
    CHECK(skies_enemy_event_row_fills_fallen(fight->row) == fight->fills_fallen, "%s: summons_fill_fallen",
          fight->name);
    CHECK(skies_enemy_event_row_summons_hp(fight->row) == 100, "%s: a summoned enemy comes with %d%% of its HP",
          fight->name, skies_enemy_event_row_summons_hp(fight->row));
    return named > 0;
}

/* Each row is asked for by the mod's events, on its own stage. */
static void test_stages(lua_State *L) {
    int written = 0;
    Battle battle;
    for (int f = 0; f < FIGHT_COUNT; f++) {
        for (int e = 0; e < 2 && FIGHTS[f].events[e] != NULL; e++) {
            char path[1300];
            char *text;
            const char *at;
            int asked = 0;
            snprintf(path, sizeof(path), "%s/%s", SKIES_CREW_MOD, FIGHTS[f].events[e]);
            text = read_file(path);
            CHECK(text != NULL, "%s cannot be read", path);
            for (at = text; at != NULL && (at = strstr(at, "request_battle(")) != NULL; at++) {
                int kind = 0, row = 0, stage = 0;
                CHECK(sscanf(at, "request_battle(%d, %d, %d", &kind, &row, &stage) == 3 && kind == 1 &&
                          row == FIGHTS[f].row && stage == FIGHTS[f].stage,
                      "%s asks for battle %d, row %d on stage %d; %s is row %d on stage %d", path, kind, row, stage,
                      FIGHTS[f].name, FIGHTS[f].row, FIGHTS[f].stage);
                asked++;
            }
            CHECK(asked > 0, "%s does not ask for %s's battle", path, FIGHTS[f].name);
            free(text);
        }
    }
    begin(L, &battle, &FIGHTS[0], 40);
    for (int row = FIRST_ROW + FIGHT_COUNT; row < SKIES_EVENT_ROWS_ALL; row++) {
        skies_enemy_event_row_added(row, &written);
        CHECK(!written, "the mod writes row %d too", row);
    }
}

/* --------------------------------------------------------------------------- */
/* The moves */

static int helping, mending; /* what Second Helping and Quiet Mending give back */

static int field_of(lua_State *L, const char *name) {
    int value;
    lua_getfield(L, -1, name);
    value = (int)lua_tointeger(L, -1);
    lua_pop(L, 1);
    return value;
}

/* A move of its own that an enemy's script may choose needs a record of its number in the enemy's action records,
 * or the battle waits for ever for a motion that never starts. The file is run, since it may make records in a
 * loop, with record() and actions() standing for themselves. */
static void test_records(lua_State *L, const struct Crew *one) {
    static const char head[] = "local function record(t) return t end local actions = record ";
    static char text[1 << 16];
    int found[MOST_ACTIONS] = {0};
    char path[1300];
    char *records;

    snprintf(path, sizeof(path), "%s/effects/bchara/mg%d_std.lua", SKIES_CREW_MOD, one->model);
    records = read_file(path);
    CHECK(records != NULL && strlen(records) + sizeof(head) < sizeof(text), "enemy %d's action records, %s, cannot be "
          "read", one->id, path);
    if (records == NULL) {
        return;
    }
    snprintf(text, sizeof(text), "%s%s", head, records);
    free(records);
    if (luaL_loadbuffer(L, text, strlen(text), path) != LUA_OK || lua_pcall(L, 0, 1, 0) != LUA_OK) {
        CHECK(0, "%s does not run: %s", path, lua_tostring(L, -1));
        lua_pop(L, 1);
        return;
    }
    for (int i = 1; lua_geti(L, -1, i) == LUA_TTABLE; i++) {
        if (field_of(L, "action") == 0x1D) {
            const int value = field_of(L, "value");
            for (int k = 0; k < MOST_ACTIONS && one->actions[k] != 0; k++) {
                found[k] |= one->actions[k] == value;
            }
        }
        lua_pop(L, 1);
    }
    lua_pop(L, 2);
    for (int k = 0; k < MOST_ACTIONS && one->actions[k] != 0; k++) {
        /* attack and guard: every fighter has them (mod_fighters_tests.c) */
        CHECK(one->actions[k] == ATTACK || one->actions[k] == GUARD || found[k],
              "enemy %d's %s has no action record in %s", one->id, action_of(one->actions[k]), path);
    }
}

/* tables/crew.lua against what enemies.lua's comments take the moves for, and each move's action record. */
static void test_moves(lua_State *L) {
    static const struct {
        int move, colour, targeting; /* 0 itself, 1 one of the party, 2 all of it */
    } EXPECTED[] = {
        {LIGHT_THE_FUSE, RED, 0},    {LONG_FUSE, RED, 2},          {POWDER_TOSS, RED, 1},
        {STEW, GREEN, 2},            {HOT_LADLE, GREEN, 1},        {SECOND_HELPING, GREEN, 0},
        {EIGHT_BELLS, BLUE, 0},      {SUNGLINT, BLUE, 1},          {BEDSIDE_MANNER, PURPLE, 1},
        {THE_OPERATION, PURPLE, 1},  {COLD_COMPRESS, PURPLE, 2},   {OVERDRIVE_1, YELLOW, 1},
        {OVERDRIVE_2, YELLOW, 1},    {OVERDRIVE_3, YELLOW, 1},     {FULL_STEAM, YELLOW, 2},
        {NOT_A_WORD, SILVER, 1},     {QUIET_MENDING, SILVER, 0},   {DEAD_RECKONING, SILVER, 2},
        {LANTERN_BLADE, RED, 1},     {LANTERN_BLADE + 1, GREEN, 1}, {LANTERN_BLADE + 2, BLUE, 1},
        {LANTERN_BLADE + 3, PURPLE, 1}, {LANTERN_BLADE + 4, YELLOW, 1}, {LANTERN_BLADE + 5, SILVER, 1},
        {ALL_HANDS, SILVER, 0},      {THE_LIGHT_DIMS, SILVER, 0},  {LAST_LIGHT, SILVER, 2},
    };
    const int count = (int)(sizeof(EXPECTED) / sizeof(EXPECTED[0]));
    int power[3] = {0}, moves = 0;

    if (luaL_loadfile(L, SKIES_CREW_MOD "/tables/crew.lua") != LUA_OK || lua_pcall(L, 0, 1, 0) != LUA_OK) {
        CHECK(0, "tables/crew.lua does not run: %s", lua_tostring(L, -1));
        lua_pop(L, 1);
        return;
    }
    lua_getfield(L, -1, "moves");
    for (lua_pushnil(L); lua_next(L, -2) != 0; lua_pop(L, 1)) {
        moves++;
    }
    CHECK(moves == count, "tables/crew.lua has %d moves, not %d", moves, count);
    for (int i = 0; i < count; i++) {
        const int move = EXPECTED[i].move;
        if (lua_geti(L, -1, move) != LUA_TTABLE) {
            CHECK(0, "tables/crew.lua has no move %s", action_of(move));
            lua_pop(L, 1);
            continue;
        }
        CHECK(field_of(L, "value_1c") == EXPECTED[i].colour && field_of(L, "targeting") == EXPECTED[i].targeting,
              "%s has colour %d and targeting %d", action_of(move), field_of(L, "value_1c"), field_of(L, "targeting"));
        if (move == EIGHT_BELLS || move == ALL_HANDS) {
            CHECK(field_of(L, "effect") == 0x2B && field_of(L, "value_18") == (move == ALL_HANDS ? DECKHAND : CROW),
                  "%s has the effect 0x%X and brings %d", action_of(move), field_of(L, "effect"),
                  field_of(L, "value_18"));
        }
        if (move == SECOND_HELPING || move == QUIET_MENDING) {
            CHECK(field_of(L, "effect") == 0x1F && field_of(L, "value_18") > 0, "%s does not heal", action_of(move));
            *(move == SECOND_HELPING ? &helping : &mending) = field_of(L, "value_18");
        }
        if (move >= OVERDRIVE_1 && move <= OVERDRIVE_3) {
            power[move - OVERDRIVE_1] = field_of(L, "power");
        }
        lua_pop(L, 1);
    }
    CHECK(power[0] < power[1] && power[1] < power[2], "the Overdrives' powers are %d, %d, %d", power[0], power[1],
          power[2]);
    lua_pop(L, 2);

    for (int i = 0; i < KIND_COUNT; i++) {
        test_records(L, &CREW[i]);
    }
}

/* --------------------------------------------------------------------------- */
/* Each fighter's own rules */

enum {
    PARTY_RANDOM = 2,
    PARTY_NOT_SILENT = 15 /* target.random_party_without_status(SILENCE) */,
    PARTY_AWAKE = 16 /* target.random_party_without_status(ASLEEP) */,
    PARTY_BEST_CASTER = 20, PARTY_HARDEST_HITTER = 21, /* target.party_best_attack() and .party_best_magic() */
    PARTY_ASLEEP = SKIES_ENEMY_PICK_WITH_STATUS + 10 /* target.random_party_with_status(ASLEEP) */
};

#define COUNT(move) (was->count[(move) - FIRST_MOVE])
/* Turns since it last chose the move; far more than any rule asks before the first. */
#define SINCE(move) (COUNT(move) == 0 ? 1000 : turn - was->at_turn[(move) - FIRST_MOVE])

/* The comments of enemies.lua as checks on one decision: `was` is the fighter as asked, `command` and `picker` what
 * it chose and for whom. Where a comment says how often, "iff" holds it both ways: not sooner, and when it is due. */
static void check_rules(const Battle *battle, const Fighter *was, int command, int picker, const char *when) {
    const char *name = battle->fight->name;
    const int round = battle->round;
    const int percent = (int)(was->hp * 100LL / was->kind->hp);
    const int below_half = percent < 50;
    const int missing = standing(battle) < 3, room = free_slot(battle) >= 0;
    const int busy = was->moved_in == round || was->chose_in == round; /* a move of this round, made or only chosen */
    const int turn = was->turns;
    const int due = was->owed != 0 && was->owed == round - 1;

#define SAY(rule) "%s, %s, round %d, turn %d, %d%% HP: %s, " rule, name, when, round, was->turns, percent,             \
                  action_of(command)

    switch (was->id) {
    case MOLL:
        CHECK(!busy || command == ATTACK, SAY("a second move in the round"));
        CHECK((command == LONG_FUSE) == (!busy && due), SAY("the fuse was lit in round %d"), was->owed);
        CHECK((command == LIGHT_THE_FUSE) == (!busy && !due && SINCE(LIGHT_THE_FUSE) >= (below_half ? 2 : 4)),
              SAY("%d turns after the last Light the Fuse"), SINCE(LIGHT_THE_FUSE));
        CHECK(command != POWDER_TOSS || picker == PARTY_HARDEST_HITTER, SAY("for picker %d"), picker);
        CHECK((command != LONG_FUSE && command != ATTACK) || picker == PARTY_RANDOM, SAY("for picker %d"), picker);
        break;
    case TEAGUE: {
        const int eats = !busy && percent < 60 && COUNT(SECOND_HELPING) < 3 && SINCE(SECOND_HELPING) >= 4;
        const int serves = !busy && !eats && turn >= 2 && SINCE(STEW) >= (below_half ? 4 : 5);
        CHECK(!busy || command == ATTACK, SAY("a second move in the round"));
        CHECK((command == SECOND_HELPING) == eats, SAY("%d helpings, the last %d turns ago"), COUNT(SECOND_HELPING),
              SINCE(SECOND_HELPING));
        CHECK((command == STEW) == serves, SAY("%d turns after the last stew"), SINCE(STEW));
        CHECK(command != HOT_LADLE || picker == PARTY_BEST_CASTER, SAY("for picker %d"), picker);
        break;
    }
    case ANSA: {
        const int rang_last = was->bells_in != 0 && was->bells_in >= round - 1;
        const int alone = standing(battle) == 1, moved_last = was->moved_in != 0 && was->moved_in == round - 1;
        CHECK(!busy || command == ATTACK, SAY("a second move in the round"));
        CHECK(command != EIGHT_BELLS || (missing && room), SAY("with %d crows"), standing(battle) - 1);
        CHECK(command != EIGHT_BELLS || !rang_last, SAY("rung in round %d too"), was->bells_in);
        /* "when both are down she does it at once, but never two rounds running" */
        CHECK(!(alone && !busy && !rang_last) || command == EIGHT_BELLS,
              SAY("alone: not at once (her last move in round %d)"), was->moved_in);
        CHECK(command != SUNGLINT || !moved_last, SAY("after another move, in round %d"), was->moved_in);
        CHECK(command != SUNGLINT || picker == PARTY_BEST_CASTER, SAY("for picker %d"), picker);
        break;
    }
    case CROW:
    case DECKHAND:
        CHECK(command == GUARD || (command == ATTACK && picker == PARTY_RANDOM), SAY("for picker %d"), picker);
        break;
    case HALE: {
        const int asleep = count_of(battle->asleep);
        const int calls = !busy && !was->patient && SINCE(BEDSIDE_MANNER) >= (below_half ? 2 : 3);
        CHECK(!busy || command == ATTACK, SAY("a second move in the round"));
        CHECK((command == THE_OPERATION) == (!busy && was->patient && asleep > 0),
              SAY("Bedside Manner in round %d, %d asleep"), was->patient, asleep);
        CHECK((command == COLD_COMPRESS) == (!busy && was->patient && asleep == 0),
              SAY("Bedside Manner in round %d, %d asleep"), was->patient, asleep);
        CHECK((command == BEDSIDE_MANNER) == calls, SAY("%d turns after the last Bedside Manner"),
              SINCE(BEDSIDE_MANNER));
        CHECK(command != THE_OPERATION || picker == PARTY_ASLEEP, SAY("for picker %d"), picker);
        CHECK((command != BEDSIDE_MANNER && command != ATTACK) || picker == PARTY_AWAKE, SAY("for picker %d"), picker);
        break;
    }
    case VOSS:
        CHECK((command == GUARD) == was->rests, SAY("Full Steam in round %d"), was->steamed);
        CHECK(was->rests || !busy || command == ATTACK, SAY("a second move in the round"));
        CHECK((command == FULL_STEAM) == (!was->rests && !busy && was->lamps == 3), SAY("%d lamps lit"), was->lamps);
        CHECK(command < OVERDRIVE_1 || command > OVERDRIVE_3 ||
                  (!was->rests && command == OVERDRIVE_1 + was->lamps),
              SAY("%d lamps lit"), was->lamps);
        CHECK(was->rests || busy || command == (was->lamps == 3 ? FULL_STEAM : OVERDRIVE_1 + was->lamps),
              SAY("%d lamps lit"), was->lamps);
        break;
    case HUSH: {
        const int silenced = count_of(battle->silent);
        const int mends = !busy && percent < 60 && COUNT(QUIET_MENDING) < 3 && SINCE(QUIET_MENDING) >= 4;
        const int reckons = !busy && !mends && turn >= 2 && SINCE(DEAD_RECKONING) >= 4;
        const int hushes = !busy && !mends && !reckons && SINCE(NOT_A_WORD) >= 3;
        CHECK(!busy || command == ATTACK, SAY("a second move in the round"));
        CHECK((command == QUIET_MENDING) == mends, SAY("%d mends, the last %d turns ago"), COUNT(QUIET_MENDING),
              SINCE(QUIET_MENDING));
        CHECK((command == DEAD_RECKONING) == reckons, SAY("%d turns after the last"), SINCE(DEAD_RECKONING));
        CHECK((command == NOT_A_WORD) == hushes, SAY("%d turns after the last"), SINCE(NOT_A_WORD));
        CHECK(command != NOT_A_WORD || picker == (silenced == 0 ? PARTY_BEST_CASTER : PARTY_NOT_SILENT),
              SAY("for picker %d with %d silenced"), picker, silenced);
        break;
    }
    case BLACKWICK: {
        const int light = (round - 1) / 2 % COLOURS;
        const int dims = !busy && !due && below_half && SINCE(THE_LIGHT_DIMS) >= 5;
        const int calls = !busy && !due && !dims && missing && room && SINCE(ALL_HANDS) >= 5;
        CHECK(!busy || command == ATTACK, SAY("a second move in the round"));
        CHECK((command == LAST_LIGHT) == (!busy && due), SAY("the light dimmed in round %d"), was->owed);
        CHECK((command == THE_LIGHT_DIMS) == dims, SAY("%d turns after it last dimmed"), SINCE(THE_LIGHT_DIMS));
        CHECK((command == ALL_HANDS) == calls, SAY("%d turns after the last call, %d deckhands"), SINCE(ALL_HANDS),
              standing(battle) - 1);
        CHECK(command < LANTERN_BLADE || command >= LANTERN_BLADE + COLOURS || command == LANTERN_BLADE + light,
              SAY("his sword burns with light %d"), light);
        break;
    }
    default:
        CHECK(0, SAY("enemy %d has no rules here"), was->id);
        break;
    }
#undef SAY
}

/* --------------------------------------------------------------------------- */
/* The play */

/* A round begins (skies_enemy_round_begins), and the party chooses by the ratings and the parts it finds. */
static void begin_round(lua_State *L, Battle *battle, const char *when) {
    for (int s = 0; s < 8; s++) {
        Fighter *self = &battle->slots[s];
        const SkiesEnemyAiBackend backend = {answer, battle, hp_percent, set_elements, show_part, with_status};
        char error[512] = "";
        int result;
        if (self->id == 0 || !self->able) {
            continue;
        }
        battle->acting = s;
        self->told = 0;
        result = skies_enemy_round_play(L, self->scope, &backend, error, sizeof(error));
        CHECK(result == (self->id == CROW || self->id == DECKHAND ? SKIES_AI_NONE : SKIES_AI_DECIDED),
              "%s, %s: enemy %d as round %d begins (%d): %s", battle->fight->name, when, self->id, battle->round,
              result, error);
        if (self->id == MOLL) { /* the fuse's end sparks from the Light to the round of the Fuse */
            const int due = self->owed != 0 && self->owed == battle->round - 1;
            CHECK(self->told == 1 && part_shown(self, spark_part) == due,
                  "%s, %s, round %d: the spark is %s, the fuse lit in round %d", battle->fight->name, when,
                  battle->round, part_shown(self, spark_part) ? "on" : "off", self->owed);
        }
        if (self->id == VOSS) { /* the lamps to be read, and the round the hand cools */
            const int cooling = self->steamed != 0 && self->steamed == battle->round - 1;
            self->rests = cooling && self->hp * 100LL / self->kind->hp >= 40;
            seen_in_play.rested += self->rests;
            seen_in_play.no_rest += cooling && !self->rests;
            CHECK(self->told == (lamp_part >= 0 ? LAMP_COUNT : 0), "%s, %s, round %d: told %d lamps",
                  battle->fight->name, when, battle->round, self->told);
            for (int i = 0; lamp_part >= 0 && i < LAMP_COUNT; i++) {
                CHECK(part_shown(self, lamp_part + i) == (i < self->lamps),
                      "%s, %s, round %d: lamp %d is %s after %d Overdrives", battle->fight->name, when, battle->round,
                      i + 1, part_shown(self, lamp_part + i) ? "lit" : "dark", self->lamps);
            }
        }
        if (self->id == BLACKWICK) { /* a light for two rounds, and his weak point the one of its pirate */
            const int light = (battle->round - 1) / 2 % COLOURS;
            const Kind *owner = &kinds[crew_of(LIGHT_OWNER[light]) - CREW];
            CHECK(memcmp(self->elements, owner->elements, sizeof(self->elements)) == 0,
                  "%s, %s, round %d: light %d, but his ratings are %d %d %d %d %d %d", battle->fight->name, when,
                  battle->round, light, self->elements[0], self->elements[1], self->elements[2], self->elements[3],
                  self->elements[4], self->elements[5]);
            CHECK(self->told == ((blade_part >= 0) + (lantern_part >= 0)) * COLOURS, "%s, %s, round %d: told %d parts",
                  battle->fight->name, when, battle->round, self->told);
            for (int i = 0; i < COLOURS; i++) {
                CHECK(blade_part < 0 || part_shown(self, blade_part + i) == (i == light),
                      "%s, %s, round %d: blade %d under light %d", battle->fight->name, when, battle->round, i, light);
                CHECK(lantern_part < 0 || part_shown(self, lantern_part + i) == (i == light),
                      "%s, %s, round %d: lantern %d under light %d", battle->fight->name, when, battle->round, i,
                      light);
            }
        }
        memcpy(self->shown, self->elements, sizeof(self->shown));
    }
}

static void decide(lua_State *L, Battle *battle, int slot, const char *when) {
    Fighter *self = &battle->slots[slot];
    const SkiesEnemyAiBackend backend = {answer, battle, hp_percent, set_elements, show_part, with_status};
    const struct Crew *one = crew_of(self->id);
    const int live = strcmp(when, "live") == 0;
    int command = 0, picker = 0, known = -1, result;
    char error[512] = "";

    battle->acting = slot;
    /* A turn, as a script can count them: each time asked for Moll and the captain, and for the rest each time
     * asked with no move made or chosen since the bell. */
    self->turns += self->id == MOLL || self->id == BLACKWICK ||
                   (self->moved_in != battle->round && self->chose_in != battle->round);
    result = skies_enemy_ai_decide(L, self->scope, &backend, &command, &picker, error, sizeof(error));
    CHECK(result == SKIES_AI_DECIDED, "%s, %s: enemy %d cannot decide (%d): %s", battle->fight->name, when, self->id,
          result, error);
    if (result != SKIES_AI_DECIDED) {
        self->last = GUARD;
        return;
    }
    for (int i = 0; i < MOST_ACTIONS && one->actions[i] != 0; i++) {
        known = one->actions[i] == command ? i : known;
    }
    CHECK(known >= 0, "%s: enemy %d chose %s, which is not one of its own: the battle would stall", battle->fight->name,
          self->id, action_of(command));
    if (known >= 0) {
        self->kind->tally[known]++;
    }
    CHECK(memcmp(self->shown, self->elements, sizeof(self->shown)) == 0,
          "%s, %s, round %d: enemy %d changes its ratings after the party has chosen", battle->fight->name, when,
          battle->round, self->id);
    check_rules(battle, self, command, picker, when);
    if (self->id == ANSA && standing(battle) == 1 && self->moved_in != battle->round) {
        seen_in_play.rang_alone += command == EIGHT_BELLS;
        seen_in_play.waited += command != EIGHT_BELLS;
    }
    if (self->id == HALE && (command == THE_OPERATION || command == COLD_COMPRESS)) {
        seen_in_play.late_operation += !live && battle->round != self->patient + 1;
        self->patient = 0;
    }
    if (command == BEDSIDE_MANNER) {
        self->patient = battle->round;
    }
    if (command == LONG_FUSE || command == LAST_LIGHT) {
        self->owed = 0;
    }
    if (command >= FIRST_MOVE && command <= LAST_MOVE) {
        const int m = command - FIRST_MOVE;
        if (live && self->count[m] != 0) {
            const int apart = battle->round - self->at_round[m] + 1; /* + 1: 0 says never twice */
            if (self->kind->live_apart[m] == 0 || apart < self->kind->live_apart[m]) {
                self->kind->live_apart[m] = apart;
            }
        }
        for (size_t i = 0; !live && i < sizeof(SPACED) / sizeof(SPACED[0]); i++) {
            if (SPACED[i].move == command && self->count[m] != 0) {
                const int least = self->hp * 100LL / self->kind->hp < 50 ? SPACED[i].apart_below_half : SPACED[i].apart;
                CHECK(battle->round - self->at_round[m] >= least, "%s, %s: %s in round %d, and in round %d before",
                      battle->fight->name, when, action_of(command), battle->round, self->at_round[m]);
            }
        }
        self->count[m]++;
        self->at_turn[m] = self->turns;
        self->at_round[m] = battle->round;
        self->chose_in = battle->round;
        if (command == QUIET_MENDING || command == SECOND_HELPING) {
            const int which = command == QUIET_MENDING;
            CHECK(self->count[m] <= 3, "%s, %s: %s %d times", battle->fight->name, when, action_of(command),
                  self->count[m]);
            seen_in_play.mends[which] =
                self->count[m] > seen_in_play.mends[which] ? self->count[m] : seen_in_play.mends[which];
        }
    }
    self->last = command;
    self->aimed = picker;
    self->asked = battle->round;
}

static void heal(Fighter *self, int by) {
    self->hp = self->hp + by > self->kind->hp ? self->kind->hp : self->hp + by;
}

/* What it chose is carried out. */
static void act(Battle *battle, int slot) {
    Fighter *self = &battle->slots[slot];
    const int command = self->last;
    if (command >= FIRST_MOVE && command <= LAST_MOVE) {
        self->moved = 1;
        self->moved_in = battle->round;
    }
    if (command == LIGHT_THE_FUSE || command == THE_LIGHT_DIMS) {
        self->owed = battle->round;
    }
    if (command >= OVERDRIVE_1 && command <= OVERDRIVE_3) {
        self->lamps++;
    }
    if (command == FULL_STEAM) {
        self->lamps = 0;
        self->steamed = battle->round;
    }
    if (command == SECOND_HELPING || command == QUIET_MENDING) {
        heal(self, command == SECOND_HELPING ? helping : mending);
    }
    if (command == BEDSIDE_MANNER && roll(100) < 60) {
        battle->asleep[roll(4)] = 1;
    }
    if (command == NOT_A_WORD && roll(100) < 50) {
        battle->silent[self->aimed == PARTY_BEST_CASTER ? 3 : roll(4)] = 1;
    }
    if (command == EIGHT_BELLS || command == ALL_HANDS) {
        const int at = free_slot(battle);
        if (command == EIGHT_BELLS) {
            self->bells_in = battle->round;
        }
        CHECK(at >= 0, "%s: %s with no room", battle->fight->name, action_of(command));
        if (at >= 0) {
            stand(&battle->slots[at],
                  skies_enemy_event_row_summon_instead(battle->fight->row, command == EIGHT_BELLS ? CROW : DECKHAND));
        }
    }
}

/* The party's blows of one moment, on one of the row's three, `share` of its HP at the most, and its cures. */
static void party_acts(Battle *battle, int member, int share, int helper_share, int cure) {
    Fighter *target = &battle->slots[roll(3)];
    battle->asleep[member] &= roll(100) >= cure;
    battle->silent[member] &= roll(100) >= cure;
    if (target->id != 0 && target->able) {
        const int helper = target->id == CROW || target->id == DECKHAND;
        target->hp -= roll(target->kind->hp / (helper ? helper_share : share) + 1);
        target->able = target->hp > 0;
    }
}

/* One battle of at most `most` rounds, `slow` times as long as a quick one. Some rounds an enemy is asleep and is
 * not asked, and some it falls asleep between its choice and its turn; with `party_first` none is asked in the
 * first. Returns whether the enemies all fell. */
static int play(lua_State *L, Battle *battle, int most, int party_first, int slow, const char *when) {
    for (battle->round = 1; battle->round <= most && standing(battle) > 0; battle->round++) {
        int asked[8] = {0};
        seen_in_play.rounds[battle->fight->row - FIRST_ROW]++;
        begin_round(L, battle, when);
        for (int s = 0; s < 8; s++) {
            Fighter *self = &battle->slots[s];
            asked[s] = self->id != 0 && self->able && !(party_first && battle->round == 1) && roll(100) >= 8;
            if (asked[s]) {
                decide(L, battle, s, when);
            }
        }
        for (int s = 0; s < 8; s++) {
            battle->slots[s].moved = 0; /* cleared once every enemy has chosen */
        }
        for (int s = 0; s < 8; s++) {
            party_acts(battle, s % 4, 24 * slow, 2, 10);
            if (asked[s] && battle->slots[s].able) {
                if (roll(100) >= 8) {
                    act(battle, s);
                } else {
                    seen_in_play.fuse_put_out += battle->slots[s].last == LIGHT_THE_FUSE;
                }
            }
        }
    }
    return standing(battle) == 0;
}

/* One battle as --live-battles plays it (as pagoda_fights_tests.c does it): the bell, then round_begins, then the
 * mark of a move used is cleared; an enemy chooses whenever its readiness fills, here up to three times between two
 * bells, and winds up, perhaps past the next bell, and is not asked again until then. A guard is not waited for. */
static void play_live(lua_State *L, Battle *battle, int most, int slow) {
    int winding[8] = {0};

    for (battle->round = 1; battle->round <= most && standing(battle) > 0; battle->round++) {
        seen_in_play.rounds[battle->fight->row - FIRST_ROW]++;
        begin_round(L, battle, "live");
        for (int s = 0; s < 8; s++) {
            battle->slots[s].moved = 0;
        }
        for (int turn = 0; turn < 24; turn++) {
            const int s = turn % 8;
            Fighter *self = &battle->slots[s];
            party_acts(battle, s % 4, 64 * slow, 14, 4);
            if (self->id == 0 || !self->able) {
                winding[s] = 0;
                continue;
            }
            if (!winding[s] && roll(100) < 60) {
                decide(L, battle, s, "live");
                winding[s] = self->last != GUARD;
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

enum { BATTLES = 120, LIVE_BATTLES = 360, FEWEST_ROUNDS = 5000 };

static void test_play(lua_State *L) {
    static const int LEVELS[] = {1, 36, 39, 45, 60, 99};
    for (int f = 0; f < FIGHT_COUNT; f++) {
        int won = 0, enough = 1;
        for (int n = 0; n < BATTLES && enough; n++) {
            const int level = LEVELS[n % 6], slow = n % 4 == 3 ? 4 : 1;
            Battle battle;
            char when[64];
            story_lanterns = (1 << (n / 6 % 7)) - 1;
            /* A battle that ends anywhere (the party lost), then one from the start, in the same
             * session: nothing of the first may be left in the second. */
            if (!begin(L, &battle, &FIGHTS[f], level)) {
                enough = 0;
                break;
            }
            play(L, &battle, 1 + n % 13, n % 5 == 0, slow, "a battle that was lost");
            begin(L, &battle, &FIGHTS[f], level);
            snprintf(when, sizeof(when), "the next battle%s", n % 2 != 0 ? ", the party alone in round 1" : "");
            won += play(L, &battle, 200, n % 2 != 0, slow, when);
        }
        CHECK(!enough || won > BATTLES * 3 / 4, "%s: the stand-in party won %d of %d: the battles say little",
              FIGHTS[f].name, won, BATTLES);
        for (int n = 0; n < LIVE_BATTLES && enough; n++) {
            Battle battle;
            story_lanterns = (1 << (n / 6 % 7)) - 1;
            begin(L, &battle, &FIGHTS[f], LEVELS[n % 6]);
            play_live(L, &battle, 200, n % 4 == 3 ? 4 : 1);
        }
        CHECK(!enough || seen_in_play.rounds[f] >= FEWEST_ROUNDS, "%s: only %d rounds were played", FIGHTS[f].name,
              seen_in_play.rounds[f]);
    }
    story_lanterns = 0;
    for (int k = 0; k < KIND_COUNT; k++) {
        for (int i = 0; i < MOST_ACTIONS && CREW[k].actions[i] != 0; i++) {
            CHECK(kinds[k].tally[i] > 0, "%s never did %s: its rules were not tried", CREW[k].name,
                  action_of(CREW[k].actions[i]));
        }
    }
    CHECK(seen_in_play.fuse_put_out > 0 && seen_in_play.rang_alone > 0 && seen_in_play.late_operation > 0 &&
              seen_in_play.mends[0] == 3 && seen_in_play.mends[1] == 3 && seen_in_play.rested > 0 &&
              seen_in_play.no_rest > 0,
          "never tried: fuse put out %d, alone %d and %d, late operation %d, mends %d and %d, rest %d and %d",
          seen_in_play.fuse_put_out, seen_in_play.rang_alone, seen_in_play.waited,
          seen_in_play.late_operation, seen_in_play.mends[0], seen_in_play.mends[1], seen_in_play.rested,
          seen_in_play.no_rest);
}

static void print_play(void) {
    printf("parts: spark %d, lamps from %d, blades from %d, lanterns from %d\n", spark_part, lamp_part, blade_part,
           lantern_part);
    for (int k = 0; k < KIND_COUNT; k++) {
        printf("  %-9s", CREW[k].name);
        for (int i = 0; i < MOST_ACTIONS && CREW[k].actions[i] != 0; i++) {
            printf(" %s %d", action_of(CREW[k].actions[i]), kinds[k].tally[i]);
        }
        printf("\n");
    }
    printf("  rounds by fight:");
    for (int f = 0; f < FIGHT_COUNT; f++) {
        printf(" %d", seen_in_play.rounds[f]);
    }
    printf("\n  live, fewest rounds between two of a move:");
    for (size_t i = 0; i < sizeof(SPACED) / sizeof(SPACED[0]); i++) {
        for (int k = 0; k < KIND_COUNT; k++) {
            const int apart = kinds[k].live_apart[SPACED[i].move - FIRST_MOVE];
            if (apart != 0) {
                printf(" %s %d (classic %d)", action_of(SPACED[i].move), apart - 1, SPACED[i].apart_below_half);
            }
        }
    }
    printf("\n  Ansa alone with no move yet: rang %d, did not %d\n", seen_in_play.rang_alone, seen_in_play.waited);
    printf("  classic Operations or Compresses later than the round after Bedside (Hale asleep, not asked): %d\n",
           seen_in_play.late_operation);
}

/* --------------------------------------------------------------------------- */
/* The numbers */

enum { STATS = 13 }; /* the ten stats, HP, experience and gold */

static void numbers_of(const unsigned char *r, int out[STATS]) {
    for (int i = 0; i < 10; i++) {
        out[i] = get16(r + 0x5C + 2 * i);
    }
    out[10] = get32(r + 0x24);
    out[11] = r[0x1E] << 8 | r[0x1F];
    out[12] = r[0x20] << 8 | r[0x21];
}

static void check_record(const struct Crew *one, const unsigned char *r) {
    const int id = one->id, level = get16(r + 0x5C), lanterns = __builtin_popcount((unsigned)story_lanterns);
    const int above = id == BLACKWICK;
    int expected = 36 + lanterns + above, party = story_level + above > 99 ? 99 : story_level + above;
    const int helper = id == CROW || id == DECKHAND, pays = (r[0x1E] << 8 | r[0x1F]) > 0;
    const int hp = get32(r + 0x24);

    expected = !story_practice && party > expected ? party : expected;
    CHECK(level == expected, "%s is level %d, not %d, with a party of level %d and %d lanterns%s", one->name, level,
          expected, story_level, lanterns, story_practice ? ", in practice" : "");
    /* The pickers of the most and the least HP look no further than 99,999. */
    CHECK(hp > 0 && hp < 99999, "%s at level %d: %d HP", one->name, level, hp);
    CHECK(pays == !helper && ((r[0x20] << 8 | r[0x21]) > 0) == !helper, "%s at level %d gives %d experience, %d gold",
          one->name, level, r[0x1E] << 8 | r[0x1F], r[0x20] << 8 | r[0x21]);
    /* Eternum fells whoever has a death rating at all (statuses 1 and 2 are death and stone). */
    for (int status = 0; status < 16; status++) {
        const int own = status == 1 || status == 2 ? 0 : 5;
        CHECK(get16(r + 0x38 + 2 * status) == own, "%s's rating for status %d is %d, not %d", one->name, status,
              get16(r + 0x38 + 2 * status), own);
    }
    CHECK(r[0x17] == one->stone, "%s's Moon Stone is %d, not %d", one->name, r[0x17], one->stone);
    for (int i = 0; i < COLOURS; i++) {
        const int rating = get16(r + 0x2C + 2 * i);
        const int side = i == one->weak ? 1 : i == one->resists ? -1 : 0;
        const int sign = rating > 10 ? 1 : rating < 10 ? -1 : 0;
        /* One weak colour and at most one resisted: a crow's are Ansa's, the captain's his first light's. */
        CHECK(rating >= 1 && rating <= 20 && sign == side, "%s's rating %d is %d", one->name, i, rating);
    }
    for (int i = 0; i < 10; i++) { /* power to quick, then attack to dodge */
        CHECK(get16(r + 0x5C + 2 * i) > 0, "%s at level %d: stat %d is %d", one->name, level, i,
              get16(r + 0x5C + 2 * i));
    }
}

/* Every level of the party with every set of lanterns won, and each again with the practice flag. */
static void test_numbers(lua_State *L) {
    static unsigned char now[KIND_COUNT][SKIES_ENEMY_RECORD_SIZE];
    static int sets[64][KIND_COUNT][STATS], before[64][KIND_COUNT][STATS];

    for (story_practice = 0; story_practice <= 1; story_practice++) {
        for (story_level = 1; story_level <= 99; story_level++) {
            for (story_lanterns = 0; story_lanterns < 64; story_lanterns++) {
                load_records(L, now);
                for (int k = 0; k < KIND_COUNT; k++) {
                    int *here = sets[story_lanterns][k];
                    check_record(&CREW[k], now[k]);
                    numbers_of(now[k], here);
                    for (int i = 0; i < STATS; i++) {
                        CHECK(story_level == 1 || here[i] >= before[story_lanterns][k][i],
                              "%s's number %d falls at level %d, lanterns 0x%X", CREW[k].name, i, story_level,
                              story_lanterns);
                        for (int bit = 0; bit < 6; bit++) { /* one lantern fewer */
                            CHECK(!(story_lanterns >> bit & 1) || here[i] >= sets[story_lanterns ^ 1 << bit][k][i],
                                  "%s's number %d falls with lanterns 0x%X at level %d", CREW[k].name, i,
                                  story_lanterns, story_level);
                        }
                    }
                }
                /* Ansa: less HP than the other five and the captain, quicker and harder to hit. */
                for (int k = 0; k < KIND_COUNT; k++) {
                    const int ansa = ANSA - MOLL;
                    if (CREW[k].id == ANSA || CREW[k].id == CROW || CREW[k].id == DECKHAND) {
                        continue;
                    }
                    CHECK(get32(now[ansa] + 0x24) < get32(now[k] + 0x24), "Ansa has no less HP than %s", CREW[k].name);
                    CHECK(get16(now[ansa] + 0x64) > get16(now[k] + 0x64), "Ansa is no quicker than %s", CREW[k].name);
                    CHECK(get16(now[ansa] + 0x6E) > get16(now[k] + 0x6E), "Ansa is no harder to hit than %s",
                          CREW[k].name);
                }
            }
            memcpy(before, sets, sizeof(before));
        }
    }
    story_practice = 0;
    story_lanterns = 0;
}

/* --------------------------------------------------------------------------- */

int main(int argc, char **argv) {
    const char *dir = SKIES_CREW_TEST_OUT;
    lua_State *L = NULL;

    verbose = argc > 1 && strcmp(argv[1], "-v") == 0;
    skies_script_set_reporter(capture);
    skies_enemy_tables_warn = row_warning;
    skies_enemy_game_set(&story);
    layout = skies_tables_layout("enemy");
    make_epevent();
    CHECK(layout != NULL && skies_enemy_block_find(SKIES_ENEMY_EVENTS, epevent, sizeof(epevent), &rows) &&
              rows.count == ROWS,
          "the made-up epevent");
    CHECK(failures == 0 && make_folder(dir) && write_epevent(dir, epevent, sizeof(epevent)),
          "cannot write the made-up disc and the mod under %s", dir);
    L = skies_script_open(dir);
    if (failures == 0 && L != NULL) {
        skies_enemy_api_install(L);
        skies_tables_install_constants(L, NULL);
        skies_enemy_scripts_load_with_mods(L, dir);
        CHECK(strstr(reports, "1 mods, 10 patches") != NULL, "the mod does not load whole: %s", reports);
    }
    if (failures == 0) {
        test_moves(L);
        test_stages(L);
        test_numbers(L);
        test_play(L);
        if (verbose) {
            print_play();
        }
    }
    skies_script_close(L);
    if (failures != 0) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("the Crewless Ship's seven fights passed\n");
    return 0;
}
