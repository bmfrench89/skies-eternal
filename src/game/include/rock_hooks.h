/*
 * Better rocks (--rocks, src/features/graphics/rocks.c, docs/rocks.md): the rock fields' tasks
 * hand over the trees they draw, the CPU drawers ask whether a model is one of them, and the
 * drawer that turns a tree's models to the camera whether one is now a solid stone. The rocks that
 * fly past the ship in a field ask to be drawn as stones too (skies_rocks_flying). Zero
 * and never called unless the option is on.
 */
#ifndef SKIES_ROCK_HOOKS_H
#define SKIES_ROCK_HOOKS_H

extern int skies_rocks_on;
enum { SKIES_ROCKS_BOULDERS, SKIES_ROCKS_CARDS, SKIES_ROCKS_PEBBLES };
extern void skies_rocks_note(const void *tree, int kind);
extern void skies_rocks_ship(const float *place);
extern int skies_rocks_stay(const void *tree);
extern int skies_rock_model(const void *model, void **vertices, void **strips, void **buffer);
extern int skies_rock_solid(const void *model);
extern int skies_rocks_flying(const void *key, const void *textures, const float *place, float size, int age);
extern int skies_rocks_bind(const void *image, void *object, int wrap_s, int wrap_t);

#endif
