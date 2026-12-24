/*
 * The place a save slot shows (fork feature; docs/saves.md, "A save in a mod's room").
 *
 * A save records its scene's save location, and the save list names it from the game's own
 * table (save_place_names). A room a mod adds keeps the location of the room it was copied from,
 * so a save in the Sky Sanctum would read "Valuan Battle Ship". The list keeps each save's
 * route beside its record (CardMenuSlot.route_1A, card_menu.h), and a route a loaded mod
 * names (a `place:` line of its mod.txt, mod_places.h) shows that name. The save itself is
 * unchanged: with the mod off the list shows the game's name again.
 */

#include "../scripting/mod_places.h"

#include <stddef.h>

extern char *const save_place_names[]; /* the save list's place names, by save location */

const char *skies_save_place_name(unsigned int location, unsigned int route) {
    const char *name = skies_mod_place((int)route);
    return name != NULL ? name : save_place_names[location];
}
