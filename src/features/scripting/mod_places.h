/*
 * The names mods give the routes they add (a fork addition; docs/modding/disc-mods.md): a
 * `place: <route> <name>` line of a mod's mod.txt, such as the bundled sky_sanctum mod's
 * `place: 360 Sky Sanctum`. A route a mod adds keeps the save location of the room the
 * player came from, so without a name the second screen and the save list would show that
 * room's place. The names are read once, when the mods' files load (mod_files.c), for the
 * mods in load order (skies_script_mods); a later mod's name for a route wins.
 */

#ifndef SKIES_MOD_PLACES_H
#define SKIES_MOD_PLACES_H

#ifdef __cplusplus
extern "C" {
#endif

/* The longest name kept, without its terminating zero; a longer one is cut. */
#define SKIES_MOD_PLACE_LENGTH 27

/* Reads the place lines of <dir>/mods/<mod>/mod.txt for each mod in load order, in place of
 * any read before; NULL reads none. Returns how many routes are named. Only printable ASCII
 * is kept (the game's fonts draw it); trailing spaces are dropped. Up to 64 routes are
 * named; a line for a route already named always takes its place. */
int skies_mod_places_load(const char *dir);

/* The name a loaded mod gives the route, or NULL. */
const char *skies_mod_place(int route);

/*
 * The notes mods give the rooms they add, for the second screen: a line of mod.txt
 *
 *   note: <route> <letters> [0x<flag>] <text>
 *
 * with the rooms as letters and spans of letters ("b-i", "ajz"). A line without a flag is a heading; one
 * with a flag is a thing to do, done once the flag is set. Read with the places above. A room shows
 * its first SKIES_MOD_NOTES_SHOWN in file order. */
#define SKIES_MOD_NOTE_LENGTH 27
#define SKIES_MOD_NOTES_SHOWN 6

typedef struct SkiesModNote {
    int route;
    unsigned int rooms; /* bit 0 is room a */
    int flag;           /* -1 for a heading */
    char text[SKIES_MOD_NOTE_LENGTH + 1];
} SkiesModNote;

/* Fills `out` with the notes of a room (letter 'a' to 'z') and returns how many, up to `most`. */
int skies_mod_notes(int route, int letter, const SkiesModNote **out, int most);

#ifdef __cplusplus
}
#endif

#endif
