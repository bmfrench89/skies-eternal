/*
 * Battle effect files from mods (fork; docs/new-moves.md part 1, effect_merge.h).
 *
 * A mod's effects/<folder>/<name>.lua changes the disc's effect file of that name
 * (effects/bchara/ma0000_std.lua is the disc's bchara/ma0000.std, as --extract-scripts
 * names them): a patch (`patch = files.bchara.ma0000_std`) replaces and adds scenes or
 * records, a whole file (what --extract-scripts writes, edited) stands in place of the
 * disc's, and a whole file under a name the disc lacks makes a new one (a new enemy's scenes
 * and action records). Mods apply in load order, each to what the ones before it made. At start-up each
 * changed file is built from the disc the game runs from and served from memory by the
 * file overlay (mod_files.c), so the battle's loaders read it as the disc's.
 *
 * Game thread, once, from skies_mod_files_load.
 */

#ifndef SKIES_MOD_EFFECTS_H
#define SKIES_MOD_EFFECTS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct SkiesDisc; /* disc_source.h */

/* A built file for the overlay: `disc_path` from the root ("/bchara/ma0000.std"), `data`
 * from malloc (the visitor keeps it), `mod` the index (in `mods`) of the last mod that
 * changed it. */
typedef void (*SkiesModEffectsVisit)(void *context, int mod, const char *disc_path, uint8_t *data, size_t length);

/*
 * Builds every disc effect file the mods `mods[0..count)` under `<scripts>/mods/` change,
 * from the disc `open_disc` gives (called only when a mod has effect files), and hands each
 * to `visit`. A mod file that cannot be used is reported with
 * its mod and path and left out (the file then stands as the mods before it made it).
 * Returns how many mod files could not be used.
 */
int skies_mod_effects_build(const char *scripts, char (*mods)[64], int count, struct SkiesDisc *(*open_disc)(void),
                            SkiesModEffectsVisit visit, void *context);

#ifdef __cplusplus
}
#endif

#endif
