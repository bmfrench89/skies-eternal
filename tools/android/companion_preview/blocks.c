/*
 * The second screen's blocks from the game's own code (preview.py --game): fills the game's real
 * structures with a made-up game, runs companion.c on it and writes what the app would read, for
 * Blocks.java to read back with the app's own classes. So the two sides are held to one layout and
 * one meaning. No disc: the names and pictures here are invented, but for the world map's places,
 * whose names and positions are in the port's source.
 *
 * companion.c is compiled into this file, so that its static blocks can be written out; what it
 * asks of the disc and of a battle's models is answered below.
 */
#include "../../../src/features/language/disc_source.h"
#include "../../../src/game/include/battle_party.h"
#include "../../../src/game/include/crew_record.h"

static SkiesDisc *made_disc_open(const char *path);
static unsigned char *made_disc_read(SkiesDisc *disc, const char *path, size_t *length);
static void made_disc_close(SkiesDisc *disc);
#define skies_disc_open made_disc_open
#define skies_disc_read made_disc_read
#define skies_disc_close made_disc_close
#define battle_character_id_exists made_character_exists
#define battle_member_find_secondary_texture made_texture
#include "../../../src/features/companion/companion.c"

#include <SDL3/SDL.h>
#include <aurora/aurora.h>

extern CrewRecord crew_records[];
extern char *item_descriptions[];
extern short battle_slot_characters[];
extern BattleParty *party_spirit;
extern int battle_mode_state;
extern unsigned char battle_round_counter;
void OSInit(void); /* dolphin/os.h, whose texture types are not the game's */
void play_time_set(int seconds);

/* The four corners' colours of made-up name tag `n`: what its portrait's are when it is read back. */
static const uint16_t inks[4] = {0xFC00, 0x83E0, 0x801F, 0xFFFF}; /* red, green, blue, white, as RGB5A3 */

static void put16(uint8_t *at, unsigned v) {
    at[0] = (uint8_t)(v >> 8);
    at[1] = (uint8_t)v;
}

static void put32(uint8_t *at, unsigned v) {
    put16(at, v >> 16);
    put16(at + 2, v & 0xFFFF);
}

/* A 64 x 64 RGB5A3 name tag: the portrait's quarters in four inks, turned by `n`; a bar for the name. */
static void made_tag(uint8_t *texels, int n) {
    int x, y;
    for (y = 0; y < 64; y++) {
        for (x = 0; x < 64; x++) {
            const int tile = (y >> 2) * 16 + (x >> 2);
            unsigned v = 0;
            if (x < 32 && y < 32) {
                v = inks[((y >> 4) * 2 + (x >> 4) + n) & 3];
            } else if (y >= 36 && y < 44 && x < 8 * (n + 1)) {
                v = 0xFFFF;
            }
            put16(texels + tile * 32 + ((y & 3) * 4 + (x & 3)) * 2, v);
        }
    }
}

static SkiesDisc *made_disc_open(const char *path) { return (SkiesDisc *)(path[0] != 0 ? inks : NULL); }
static void made_disc_close(SkiesDisc *disc) { (void)disc; }

/* The regions, and a battle model with two textures of which the second is the tag (word_pictures.c's layout). */
static unsigned char *made_disc_read(SkiesDisc *disc, const char *path, size_t *length) {
    const size_t table = 0x20, images = 0x100, image = 0x20 + 64 * 64 * 2;
    unsigned char *file;
    int i, member;
    (void)disc;
    if (strcmp(path, REGION_FILE) == 0) {
        file = malloc(REGION_BYTES);
        for (i = 0; i < REGION_BYTES; i++) {
            file[i] = (unsigned char)((i % 28 / 7 + i / 28 % 24 / 6 * 4) % 13);
        }
        *length = REGION_BYTES;
        return file;
    }
    if (sscanf(path, "bchara/ma%03d.mld", &member) != 1 || member == 3) {
        return NULL; /* one that is not there */
    }
    file = calloc(1, images + 0x40 + image);
    put32(file + 0x10, (unsigned)table);
    put32(file + table, 2);
    strcpy((char *)file + table + 4, "SKIN01");
    put32(file + table + 4 + 0x28, 0x40);
    snprintf((char *)file + table + 4 + 0x2C, 0x20, member % 2 ? "ts101%03d" : "TSE01%03d", member);
    put32(file + table + 4 + 0x2C + 0x28, (unsigned)image);
    memcpy(file + images, "GCIX", 4);
    memcpy(file + images + 0x10, "GVRT", 4);
    memcpy(file + images + 0x40, "GCIX", 4);
    memcpy(file + images + 0x50, "GVRT", 4);
    file[images + 0x50 + 11] = 5;
    put16(file + images + 0x50 + 12, 64);
    put16(file + images + 0x50 + 14, 64);
    made_tag(file + images + 0x60, member);
    *length = images + 0x40 + image;
    return file;
}

/* A battle's name tags: each slot its own texture list in the console's memory. */
static unsigned char *memory;
static int fighting[12];
enum { QUICK_STAT = 4 };

int made_character_exists(int slot) { return fighting[slot]; }

void *made_texture(int slot, int16_t *index) {
    unsigned char *at = memory + 0x4000 * slot;
    TextureList *list = (TextureList *)at;
    TextureName *name = (TextureName *)(at + 0x20);
    TextureRecord *record = (TextureRecord *)(at + 0x40);
    TextureSlot *cached = (TextureSlot *)(at + 0x80);
    list->names_00 = GUEST(name);
    list->count_04 = 1;
    name->flags_04 = TEXTURE_BOUND;
    name->record_08 = GUEST(record);
    record->slot_0C = GUEST(cached);
    cached->image_04.format_00 = GX_TF_RGB5A3;
    cached->image_04.width_0C = cached->image_04.height_10 = 64;
    cached->image_04.data_1C = GUEST(at + 0x200);
    made_tag(at + 0x200, slot);
    *index = 0;
    return list;
}

static char *words(const char *text) {
    static size_t used;
    char *at = (char *)memory + 0x80000 + used;
    strcpy(at, text);
    used += strlen(text) + 1;
    return at;
}

static void set_flag(int flag) { event_flag_bits[flag >> 5] |= 1u << (flag & 31); }

static void made_game(void) {
    static const char *const party[4] = {"Vyse", "Aika", "Fina", "Gilder"};
    static const int who[4] = {0, 1, 2, 5};
    char *volatile *names = (char *volatile *)save_place_names; /* const to the game's code, filled from the disc */
    int i, k;
    for (i = 0; i < 4; i++) {
        CharacterRecord *r = &game_progress.characters[who[i]];
        game_progress.party[i] = (signed char)who[i];
        strcpy(r->name, party[i]);
        r->level = (signed char)(20 + i);
        r->hp = (short)(1000 - 200 * i);
        r->max_hp = 1200;
        r->mp = (signed char)(5 + i);
        r->max_mp = 20;
        r->exp = 70000 + i;
        r->spirit = 4;
        r->max_spirit = 9;
        r->weapon = (short)(1 + i);
        r->armor = (short)(0x50 + i);
        r->accessory = (short)(i == 2 ? -1 : 0xA0 + i);
        r->weapon_element = (signed char)i;
        *(int32_t *)(party_derived_stats + who[i] * 0x78 + 0x18) = 3000 + i;
        for (k = 0; k < 10; k++) {
            *(int16_t *)(party_derived_stats + who[i] * 0x78 + 0x48 + 2 * k) = (int16_t)(100 * i + k);
        }
        snprintf(item_data_row(1 + i), 17, "Blade %d", i);
        snprintf(item_data_row(0x50 + i), 17, "Coat %d", i);
        snprintf(item_data_row(0xA0 + i), 17, "Charm %d", i);
        game_progress.cells_354[i] = (InventoryCell){(short)(1 + i), 1, 0};
        game_progress.cells_494[i] = (InventoryCell){(short)(0x50 + i), 2, 0};
        game_progress.cells_5D4[i] = (InventoryCell){(short)(0xA0 + i), 1, 0};
    }
    for (i = 4; i < 80; i++) {
        game_progress.cells_354[i].id = game_progress.cells_494[i].id = game_progress.cells_5D4[i].id = -1;
    }
    for (i = 0; i < 80; i++) {
        game_progress.cells_714[i].id = game_progress.cells_854[i].id = -1;
    }
    for (i = 0; i < 40; i++) {
        game_progress.cells_A0C[i].id = game_progress.cells_AAC[i].id = -1;
    }
    for (i = 0; i < 30; i++) {
        game_progress.cells_994[i].id = -1;
    }
    for (i = 0; i < 3; i++) {
        game_progress.ship_items_158A[i] = -1;
    }
    for (i = 0; i < 5; i++) {
        game_progress.ship_parts[i] = -1;
    }
    /* Windows-1252, and a description over two lines. */
    strcpy(item_data_row(0xF0), "Caf\xE9 cr\xE8me");
    item_descriptions[0] = words("Warm and sweet.\nFor one ally.");
    game_progress.cells_714[0] = (InventoryCell){0xF0, 12, 0};
    strcpy(item_data_row(0xF3), "Rope");
    game_progress.cells_714[3] = (InventoryCell){0xF3, 99, 0}; /* past a gap, and with no description */
    strcpy(item_data_row(0x190), "Long Gun");
    game_progress.cells_A0C[0] = (InventoryCell){0x190, 2, 0};
    game_progress.ship_parts[0] = 0x190;
    game_progress.gold = 48250;
    game_progress.enemies_defeated = 777;
    game_progress.chams = 17;
    game_progress.abirik_chams = 2;
    party_derived_stats[0x2DA] = 3;
    strcpy(vyse_titles + 3 * 0x22, "Vyse the Tested");
    play_time_set(3 * 3600 + 25 * 60 + 7);
    for (i = 0; i < 22; i++) {
        snprintf(crew_records[i].name, sizeof(crew_records[i].name), "Sailor %d", i);
        if (i % 3 == 0) {
            set_flag(0x40F + i);
        }
    }
    for (i = 0; i < 88; i += 2) {
        set_flag(0xB54 + i);
    }
    for (i = 0; i < COMPANION_SAVE_PLACES; i++) {
        names[i] = words(i == 7 ? "Lantern Isle" : i == 0x3C + 5 ? "Amber Reach" : i >= 0x3C ? "Region" : "Elsewhere");
    }
    /* The world map's squares are flagged from the last to the first: uncover rows 0 to 7, columns 0 to 9. */
    for (i = 0; i < 12; i++) {
        for (k = 0; k < 14; k++) {
            if (i < 8 && k < 10) {
                set_flag(0x520 + (11 - i) * 14 + (13 - k));
            }
        }
    }
    for (i = 0; i < 29; i++) {
        set_flag(0x500 + i);
    }
    set_flag(0x19B);              /* the story hides place 5, */
    script_byte_variables[6] = 15; /* and places 3 and 4 */
    script_byte_variables[0x30] = 1;
    script_byte_variables[0x2C] = 7; /* the last save point used, which was elsewhere */
}

static void write_file(const char *folder, const char *scene, const char *name, const void *data, size_t size) {
    char path[1024];
    FILE *f;
    snprintf(path, sizeof(path), "%s/%s.%s", folder, scene, name);
    f = fopen(path, "wb");
    if (f == NULL || fwrite(data, 1, size, f) != size) {
        fprintf(stderr, "cannot write %s\n", path);
        exit(2);
    }
    fclose(f);
}

static void write_blocks(const char *folder, const char *scene) {
    static CompanionBook read;
    static CompanionPictures seen;
    SkiesCompanionSnapshot now;
    if (!skies_companion_copy(&now, &shown, sizeof(now), &shown.seq) || !skies_companion_book_read(&read) ||
        !skies_companion_copy(&seen, &pictures, sizeof(seen), &pictures_seq)) {
        fprintf(stderr, "%s: a block could not be read\n", scene);
        exit(2);
    }
    write_file(folder, scene, "snapshot", &now, sizeof(now));
    write_file(folder, scene, "book", &read, sizeof(read));
    write_file(folder, scene, "pictures", &seen, sizeof(seen));
}

/* One more frame on route `route`, and what the page must say then. */
static void expect(const char *what, int route, int letter, int kind, const char *place) {
    *(int32_t *)(party_route + 4) = route;
    party_route[8] = (unsigned char)letter;
    skies_companion_frame();
    if (shown.kind != kind || strcmp(shown.place, place) != 0) {
        fprintf(stderr, "%s: kind %d, \"%s\" instead of %d, \"%s\"\n", what, shown.kind, shown.place, kind, place);
        exit(1);
    }
}

int main(int argc, char **argv) {
    static FieldActor ship;
    static SkiesBattleMember members[12];
    static BattleParty spirit;
    static uint32_t flags_before[128];
    static char region[sizeof(shown.place)];
    AuroraConfig config = {0};
    uint8_t chart[COMPANION_CHART_BYTES];
    int i;
    if (argc != 2) {
        return 2;
    }
    config.appName = "companion-blocks";
    config.desiredBackend = BACKEND_NULL;
    config.windowWidth = config.windowHeight = 64;
    config.mem1Size = SKIES_MEM1_SIZE;
    aurora_initialize(argc, argv, &config);
    OSInit(); /* the memory of the console's that guest addresses are in */
    memory = (unsigned char *)HOST(0x90100000u);

    main_mode = MAIN_MODE_TITLE;
    skies_companion_disc("made up");
    skies_companion_configure();
    showing = 1; /* as CompanionPresentation tells it: without a second screen it does nothing */
    skies_companion_frame();
    if (shown.kind != COMPANION_TITLE || shown.crew != 0 || shown.party[0].character != -1 || regions_state != 0) {
        fprintf(stderr, "the title shows something of a game\n");
        return 1;
    }
    made_game();
    memcpy(flags_before, event_flag_bits, sizeof(flags_before));

    main_mode = MAIN_MODE_FIELD;
    *(int32_t *)(party_route + 4) = 101;
    party_route[8] = 'b';
    for (i = 0; i < 500 && portraits_state != 4; i++) { /* the disc is read on a thread of its own */
        skies_companion_frame();
        SDL_Delay(2);
    }
    skies_companion_frame();
    write_blocks(argv[1], "town");

    ship.position.x = 0.0f; /* over plane 1's (292 + 16 - 8 - 36) / 16 = 16.5 across */
    ship.position.y = 30.1f;
    ship.position.z = 28.0f * 60.0f;
    player_actor = &ship;
    *(int32_t *)(party_route + 4) = WORLD_MAP_ROUTE;
    skies_companion_frame();
    write_blocks(argv[1], "sky");
    memcpy(region, shown.place, sizeof(region));
    ship.position.x = 9000.0f; /* the Dark Rift's own space: on the chart the ship stays where it was */
    expect("the Dark Rift", 122, 'a', COMPANION_SKY, "The Dark Rift");
    if (shown.map != 1 || shown.map_x != 16.5f) {
        fprintf(stderr, "the Dark Rift: the ship is at %f on plane %d\n", (double)shown.map_x, shown.map);
        return 1;
    }
    ship.position.x = 0.0f;
    expect("back over the world", WORLD_MAP_ROUTE, 'o', COMPANION_SKY, region);
    expect("a place of the world map's", 2, 'a', COMPANION_FIELD, "Pirate Isle");
    expect("a place inside one", 5, 'a', COMPANION_FIELD, "Valua, Lower City");
    expect("a scene of no one place", 126, 'f', COMPANION_FIELD, "");
    expect("off again", WORLD_MAP_ROUTE, 'o', COMPANION_SKY, region);

    main_mode = MAIN_MODE_BATTLE;
    battle_mode_state = 5;
    battle_round_counter = 4;
    party_spirit = &spirit;
    spirit.current = 7;
    spirit.limit = 21;
    for (i = 0; i < 6; i++) {
        const int slot = i < 4 ? i : i == 4 ? 4 : 6; /* the enemy of slot 5 is gone */
        battle_members[slot] = &members[slot];
        battle_slot_characters[slot] = (short)(i < 4 ? game_progress.party[i] : 40 + i);
        fighting[slot] = 1;
        members[slot].hp = 500 + slot;
        members[slot].hp_max = 800;
        members[slot].status = slot == 1 ? 0x80 : 0;
        members[slot].values[2] = (short)(10 + slot);
        /* What the battle has cost a member, and what they changed in it: the records know nothing of it. */
        members[slot].mp = (signed char)(1 + slot);
        members[slot].max_mp = 20;
        members[slot].stats[QUICK_STAT] = (short)(600 + slot);
        members[slot].extras[0] = (short)(700 + slot);
        members[slot].weapon = members[slot].armor = members[slot].accessory = -1;
        members[slot].weapon_element = (signed char)(5 - slot);
    }
    members[0].weapon = 2;
    battle_slot_characters[2] = -2; /* Fina has fallen */
    members[2].hp = 0;
    members[2].status = 0x100;
    for (i = 0; i < 80; i++) {
        spirit.items[i].id = -1;
    }
    spirit.items[0] = (BattleItem){0xF3, 98, 0}; /* one rope used, and the last of the coffee */
    skies_companion_frame();
    write_blocks(argv[1], "battle");
    /* It is lost: the page keeps its end, though the members are freed under the question. */
    battle_mode_state = 9;
    for (i = 0; i < 12; i++) {
        battle_members[i] = NULL;
    }
    skies_companion_frame();
    write_blocks(argv[1], "lost");
    battle_mode_state = 0;
    main_mode = MAIN_MODE_FIELD;
    player_actor = NULL;
    expect("the game over", 90, 'a', COMPANION_TITLE, "");
    expect("the title's scene", 299, 'a', COMPANION_TITLE, "");

    companion_chart(chart);
    write_file(argv[1], "all", "chart", chart, sizeof(chart));
    /* Nothing of the game's changes by being looked at. */
    if (memcmp(flags_before, event_flag_bits, sizeof(flags_before)) != 0) {
        fprintf(stderr, "the companion changed the story's flags\n");
        return 1;
    }
    puts("blocks written");
    fflush(stdout);
    _Exit(0); /* nothing was drawn, and nothing is to be saved */
}
