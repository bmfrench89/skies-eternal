/*
 * What a battle's wheel task, on foot or between ships, draws for the port's battle bar (--battle-bar,
 * src/features/controls/battle_bar.c) in place of the wheel, in the 640x480 screen's units (a wide
 * picture goes on past its sides): the bar's own pieces under the game's pictures, those, and the
 * words over them (skies_battle_bar_paint, battle_bar_draw.cpp). Plain C types only.
 */
#ifndef SKIES_BATTLE_BAR_ART_H
#define SKIES_BATTLE_BAR_ART_H

#ifdef __cplusplus
extern "C" {
#endif

enum {
    BAR_ART_GEAR,     /* a command's gear, `id` its place on the wheel, about the rectangle's middle */
    BAR_ART_PORTRAIT, /* the party character `id`, filling the rectangle */
    BAR_ART_AILMENT,  /* the status box's icon `id`, 0 to 10, filling it */
    BAR_ART_ICON      /* a ship battle's list icon, sprite group `id`, about the rectangle's middle */
};

typedef struct BattleBarArt {
    int kind, id;
    float x, y, w, h;
    float bright;        /* 1 as it is, less when it can't be chosen */
    int held;            /* a dragged command's: between ships it goes over the turn grid */
} BattleBarArt;

int skies_battle_bar_active(void);
int skies_battle_bar_hides_wheel(void);
int skies_battle_bar_art(int index, BattleBarArt *art); /* 0 past the last; in the order to draw them */
/* What lies under the game's pictures, what lies over them, and between ships what lies over the turn grid. */
enum { BAR_PAINT_UNDER, BAR_PAINT_OVER, BAR_PAINT_GRID };
void skies_battle_bar_paint(int pass, float depth); /* from `depth` on, nearer by less than 0.004 */
void ship_bar_draw_on_grid(void);                   /* command_wheel.c, for the grid's task */

#ifdef __cplusplus
}
#endif

#endif
