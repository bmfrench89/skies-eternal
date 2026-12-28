/*
 * Save states: the name of the place a state is saved in, for its slot (docs/save-states.md).
 *
 * The game has no name for the scene it is in. Its own save files show one (save_place_names, the
 * "#n name" of a card slot), but a scene's save point picks it as it is touched, just before the
 * save, and it then stays whatever scene comes next; and it names the save point ("Maramba Inn").
 * So the places are named here, by the scene's route and letter. The world map's regions are the
 * game's names, looked up from where the ship is as the save menu does (card_menu_load_location_file).
 * A battle keeps the scene it began in, so it has that scene's name, or the region it began in.
 */

#include "save_state.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <dolphin/dvd.h>

#include "../../game/include/main_mode.h"
#include "../../host/platform.h"
#include "../scripting/mod_places.h"

#define MODULE "skies::state"

#define PLACES 75 /* save_place_names */
#define WORLD_MAP_ROUTE 99
#define SKY_ISLAND_ROUTE 20
#define TENKOU_FLAG 0x16E
#define ACTOR_X 0x38
#define ACTOR_Z 0x40
#define NO_RESUME 3.4028235e38f /* player_resume_x when no pose is kept */

extern int32_t main_mode;
extern int8_t *const save_place_names[];
extern uint8_t party_route[]; /* +0x04: the route, +0x08: its letter */
extern uint32_t event_flag_bits[];
extern unsigned char *player_actor;
extern float player_resume_x, player_resume_z; /* where the player was when the battle began */
extern char card_menu_load_location_file_path[];
extern int32_t worldmap_region_code_at_player(uint8_t *table);

/*
 * The scenes' places; the first row that fits a scene names it. Read from every field script's
 * dialogue, speakers and warps (2026-12-24). A scene shown in several places is a "Cutscene", and
 * so are two whose place would tell too much (028e plays in the opening too) or isn't said (126f).
 * The island of 020 is named in skies_state_area. 090a, 098a and 199f are no places.
 */
static const struct {
    short first, last;
    const char *letters; /* NULL for every letter */
    const char *name;
} places[] = {
    {101, 101, NULL, "Valuan Battle Ship"},
    {2, 2, NULL, "Pirate Isle"},
    {103, 103, NULL, "Shrine Island"},
    {4, 4, NULL, "Sailors' Island"},
    {5, 5, NULL, "Valua, Lower City"},
    {106, 106, "b", "Valua, Coliseum"},
    {106, 106, NULL, "Valua, Catacombs"},
    {107, 107, "de", "Valua"},
    {107, 107, NULL, "Valua, Upper City"},
    {116, 116, NULL, "Grand Fortress"},
    {8, 8, NULL, "Maramba"},
    {109, 109, NULL, "Temple of Pyrynn"},
    {10, 10, NULL, "Horteka"},
    {111, 111, NULL, "Moon Stone Mountain"},
    {112, 112, NULL, "Rixis"},
    {13, 13, NULL, "Nasrad"},
    {115, 115, NULL, "Daccat's Island"},
    {17, 17, "a", "Deserted Island"},
    {17, 17, NULL, "Crescent Isle"},
    {18, 18, NULL, "Esparanza"},
    {19, 19, NULL, "Yafutoma"},
    {121, 121, NULL, "Mount Kazai"},
    {122, 122, NULL, "The Dark Rift"},
    {123, 123, NULL, "Glacia"},
    {125, 125, "c", "Stone Tablet"},
    {125, 125, NULL, "Maw of Tartas"},
    {126, 126, "f", "Cutscene"},
    {126, 126, NULL, "Dangral Island"},
    {127, 127, NULL, "Deep Sky"},
    {28, 28, "e", "Cutscene"},
    {28, 28, NULL, "Great Silver Shrine"},
    {130, 130, NULL, "Galcian's Ship"},
    {131, 131, "a", "Shrine Island"},
    {131, 131, NULL, "Soltis"},
    {32, 32, NULL, "Albatross"},
    {33, 33, NULL, "Little Jack"},
    {34, 34, NULL, "Delphinus"},
    {35, 35, NULL, "Delphinus"},
    {200, 201, NULL, "Valuan Battle Ship"},
    {202, 202, NULL, "Pirate Isle"},
    {204, 204, NULL, "Nasr"},
    {208, 208, NULL, "Ixa'taka"},
    {209, 209, NULL, "Valua"},
    {213, 213, NULL, "Valuan Ship"},
    {215, 215, NULL, "Ixa'taka"},
    {216, 216, NULL, "Little Jack"},
    {219, 219, NULL, "Clara's Ship"},
    {220, 220, NULL, "Little Jack"},
    {222, 222, NULL, "Claudia"},
    {230, 230, NULL, "Valua Palace"},
    {232, 232, NULL, "Yafutoma Palace"},
    {235, 235, NULL, "Ixa'taka"},
    {236, 236, NULL, "Gordo's Bistro"},
    {237, 237, NULL, "Ilchymis' Island"},
    {238, 238, NULL, "Ryu-kan's Island"},
    {239, 239, NULL, "Hamachou Island"},
    {241, 241, NULL, "Ixa'taka"},
    {242, 242, NULL, "Esparanza"},
    {247, 247, NULL, "Yafutoma"},
    {251, 251, NULL, "Crescent Isle"},
    {253, 253, NULL, "Grand Fortress"},
    {292, 292, NULL, "Little Jack"},
    {200, 399, NULL, "Cutscene"},
    {500, 599, NULL, "Ship battle"},
};

/* The place name's index for where the ship is on the world map, or -1. */
static int region(void) {
    static uint8_t *cells; /* the disc's map of the regions, read once */
    static int read;
    unsigned char *const player = player_actor;
    unsigned char ship[ACTOR_Z + sizeof(float)] = {0};
    int code;

    if (!read) {
        size_t size;
        read = 1;
        cells = skies_disc_read_whole(DVDConvertPathToEntrynum(card_menu_load_location_file_path), &size);
    }
    if (cells == NULL) {
        return -1;
    }
    /* The game's own lookup reads the player's actor, which there is none of in a battle and while
     * the map comes back after it: the pose the field kept to go back to stands in. */
    if (main_mode == MAIN_MODE_BATTLE || player == NULL) {
        if (player_resume_x == NO_RESUME) {
            return -1;
        }
        memcpy(ship + ACTOR_X, &player_resume_x, sizeof(float));
        memcpy(ship + ACTOR_Z, &player_resume_z, sizeof(float));
        player_actor = ship;
    }
    code = worldmap_region_code_at_player(cells);
    player_actor = player;
    return code;
}

/*
 * skies_state_area (port; save states).
 * Game: none; the slots show it.
 * In: out and its size.
 * Out: none.
 * Side effects: writes the place's name to out as UTF-8, or nothing where it has none. Reads the
 *   regions' map from the disc the first time it is asked on the world map.
 * Confirmed: the development notes, "The place's name".
 */
void skies_state_area(char *out, size_t size) {
    const int route = *(const int32_t *)(party_route + 4);
    const char letter = (char)party_route[8];
    out[0] = '\0';
    if (main_mode == MAIN_MODE_TITLE) {
        snprintf(out, size, "Title screen");
    } else if (main_mode == MAIN_MODE_ENDING) {
        snprintf(out, size, "Ending");
    } else if (main_mode != MAIN_MODE_FIELD && main_mode != MAIN_MODE_BATTLE) {
        return;
    } else if (route == WORLD_MAP_ROUTE) {
        const int index = region();
        if (index >= 0 && index < PLACES && save_place_names[index] != NULL) {
            skies_game_text_utf8((const char *)save_place_names[index], out, size);
            if (out[0] >= 'a' && out[0] <= 'z') { /* "the Dark Rift" */
                out[0] = (char)(out[0] - 'a' + 'A');
            }
        } else {
            snprintf(out, size, "World map");
        }
    } else if (route == SKY_ISLAND_ROUTE) {
        /* The one island goes by two names; its save point tells them apart by this flag. */
        const int named = event_flag_bits[TENKOU_FLAG / 32] >> (TENKOU_FLAG % 32) & 1;
        snprintf(out, size, "%s", named ? "Tenkou Island" : "Exile Island");
    } else if (skies_mod_place(route) != NULL) { /* fork: a route a mod adds, by its mod.txt */
        snprintf(out, size, "%s", skies_mod_place(route));
    } else {
        for (size_t i = 0; i < sizeof(places) / sizeof(places[0]); i++) {
            if (route >= places[i].first && route <= places[i].last &&
                (places[i].letters == NULL || (letter != '\0' && strchr(places[i].letters, letter) != NULL))) {
                snprintf(out, size, "%s", places[i].name);
                return;
            }
        }
    }
}
