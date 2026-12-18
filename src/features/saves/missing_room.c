/*
 * A save in a room no file holds (docs/saves.md, "A save in a mod's room"). A save made in
 * a room a mod adds (the Sky Sanctum's route 360) still names that room once the mod is
 * turned off or removed, and the field then asks for a stage file the disc lacks: the
 * console would crash there, and the port did (file_request_pump_queue, a null file,
 * 2026-12-18). On such a load the game goes to the world map instead, at the spot its
 * script gives a scene with no story of its own (variable 15 = 0, the start script's
 * default branch), in the phase the ship's class names, as route 99's set-up does
 * (script byte 6 + 'a'). A save whose room exists loads as retail.
 */

#include "platform.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MODULE "skies::save"
#define WORLD_MAP 99

extern uint8_t party_route[];           /* +0x00 and +0x04: the route; +0x08: its letter */
extern uint8_t script_byte_variables[]; /* +0x06: the ship's class, the world map's letter */
extern int file_exists_on_disc(const char *path);
extern void script_set_variable15(int32_t value);

/* Whether the disc, or a mod's added file, holds route `route` letter `letter`'s stage. */
static int room_exists(int32_t route, char letter) {
    char path[32];
    snprintf(path, sizeof(path), "/field/me%03d%c.sct", (int)route, letter);
    if (file_exists_on_disc(path)) {
        return 1;
    }
    snprintf(path, sizeof(path), "/field/ME%03d%c.sct", (int)route, letter >= 'a' && letter <= 'z' ? letter - 32 : letter);
    return file_exists_on_disc(path);
}

/* Called by save_restore_game_from_image once the route and variable 15 are restored. */
void skies_load_missing_room(void) {
    int32_t route, world = WORLD_MAP;
    char letter = (char)party_route[8], phase;

    memcpy(&route, party_route, sizeof(route));
    if (route < 0 || route > 999 || !((letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z')) ||
        room_exists(route, letter)) {
        return;
    }
    phase = (char)('a' + script_byte_variables[6]);
    if (phase < 'a' || phase > 'z' || !room_exists(WORLD_MAP, phase)) {
        phase = 'a';
    }
    memcpy(party_route, &world, sizeof(world));
    memcpy(party_route + 4, &world, sizeof(world));
    party_route[8] = (uint8_t)phase;
    script_set_variable15(0);
    skies_log(SKIES_LOG_WARNING, MODULE,
              "the save is in route %d%c, which no file holds (a mod's room with the mod off?); it loads on the "
              "world map (me099%c) instead",
              (int)route, letter, phase);
}
