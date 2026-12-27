/*
 * Islands mods put on the world map (a fork addition; docs/modding/islands.md): a mod's
 * islands.lua, beside its rules.lua, says which model files stand in the sky and where:
 *
 *     island {
 *       file = "isle.mld",                 -- a file of the mod's files/field, made with
 *                                          -- tools/models/models.py island
 *       near = 4035,                       -- it hangs from this landing of the disc's map
 *       at = { 200, -350 },                -- so far from it in x and in z
 *       height = 250,
 *       turn = 0,                          -- degrees
 *       landings = {                       -- the places to land it holds, by their keys
 *         [4362] = { name = "The Isle", reach = 110 },
 *       },
 *     }
 *
 * On the world map x grows to the west and z to the north (the map screen draws it so:
 * worldmap_region_code_at_player), the other way round from a room. Without `near`, `at` is a
 * place on the map (x -8400 to 8400, z -7200 to 7200). Pressing A
 * at a landing runs the world map script's entry of its key (M04362), which the mod adds
 * with events/add/me099.lua.
 *
 * The files run in load order (skies_script_mods). One with a fault is reported and adds
 * nothing; an island whose file an earlier mod's has takes its place. island_tasks.c loads
 * and runs the islands; the game's landing label (route_markers.c) asks for the landings.
 */

#ifndef SKIES_MOD_ISLANDS_H
#define SKIES_MOD_ISLANDS_H

#ifdef __cplusplus
extern "C" {
#endif

#define SKIES_MOD_ISLANDS_MAX 16
#define SKIES_MOD_ISLAND_LANDINGS_MAX 4

/* The furthest an island may be from the landing it hangs from: with more, the map would
 * still have the island up when it has let go of the cell the landing is in. */
#define SKIES_MOD_ISLAND_FURTHEST 1200.0f

typedef struct SkiesModLanding {
    int key;
    float reach;   /* how close the camera has to be for the label and for A */
    char name[28]; /* the label */
} SkiesModLanding;

typedef struct SkiesModIsland {
    char file[32]; /* its name in the disc's field folder */
    int near;      /* the key of the landing it hangs from, or 0 */
    float x, z;    /* from that landing, or on the map */
    float height;
    float turn; /* degrees */
    int landing_count;
    SkiesModLanding landings[SKIES_MOD_ISLAND_LANDINGS_MAX];
} SkiesModIsland;

/* Runs <dir>/mods/<mod>/islands.lua for each mod in load order, in place of any run
 * before. Returns how many islands there are. */
int skies_mod_islands_load(const char *dir);

/* Runs one file's source (named `name` in messages). 0 and the reason when it fails; it
 * has added nothing then. */
int skies_mod_islands_run(const char *source, unsigned long length, const char *name, char *error,
                          unsigned long error_size);

/* No island. */
void skies_mod_islands_reset(void);

int skies_mod_island_count(void);
const SkiesModIsland *skies_mod_island(int index);

/* The landing of a key of any mod's island, or NULL. */
const SkiesModLanding *skies_mod_landing(int key);

/* What the game's landing label asks of a key its own table has not got: how close the
 * camera has to be (0 for a key of nobody's), and the name (NULL likewise). */
float skies_mod_landing_reach(int key);
const char *skies_mod_landing_name(int key);

#ifdef __cplusplus
}
#endif

#endif
