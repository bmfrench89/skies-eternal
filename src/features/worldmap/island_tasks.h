/*
 * The mods' islands on the world map, as the game runs them (a fork addition;
 * docs/modding/islands.md, mod_islands.h). map_cells.c calls these; the comments there say
 * "skies: mods' islands".
 */

#ifndef SKIES_ISLAND_TASKS_H
#define SKIES_ISLAND_TASKS_H

/* The map begins: a task for each island, after `grid`, the task of the map's cells. Called
 * before the cells' own tasks are made, so that these run after them in a frame. */
void skies_islands_begin(void *grid);

/* A cell of the disc's map is loaded: finds the landings in it that islands hang from. */
void skies_islands_cell_loaded(void *file);

/* Whether every island near the ship is up. The map stays covered until its first cells and
 * these are; from the first time this says so on, islands load behind the game's back. */
int skies_islands_ready(void);

/* The map ends. */
void skies_islands_end(void);

#endif
