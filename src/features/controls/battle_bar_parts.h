/*
 * What the battle bar's two halves share (docs/controls.md, "The battle bar"): battle_bar.c, which has
 * the hand, the presses and the battles on foot, and ship_bar.c, which has the ship battles.
 */
#pragma once

#include "battle_bar.h"

struct PADStatus;

/* Clicks, taps and keys since the last read. A drop is a drag let go away from where it began. */
enum { TAP_POINT, TAP_DROP, TAP_BACK, TAP_NUMBER };
typedef struct BarTap {
    int kind;
    float x, y;
    int touch, number;
} BarTap;

/* The order as far as it is known. */
typedef struct BarGoal {
    int kind, id;    /* a command (a ship's: SHIP_CARD_*), and its spell, item, gun or crew member */
    int target;      /* on foot: who gets it */
    int round, last; /* between ships: when it plays, and the last round a gun runs to or lands in */
    int settled;     /* nothing is left to choose: the walk goes to its end */
} BarGoal;

/* A press the menus are to get: a button, or the stick (which --battle-buttons leaves to the menus). */
enum { STICK_NONE, STICK_LEFT, STICK_RIGHT, STICK_UP, STICK_DOWN };

/* One kind of battle. */
typedef struct BarBattle {
    int (*up)(void);                      /* reads its menus; 0 when none is up */
    int (*rest)(void);                    /* they take input now */
    void (*refresh)(void);                /* works out what is on the bar */
    void (*take_tap)(const BarTap *tap);
    int (*carries)(float x, float y);     /* what is there can be dragged to its place: 1 picked up first, 2 slid along */
    int (*next_press)(int *stick);        /* the press a step nearer to the goal; 0 for none */
    unsigned int (*mark)(void);           /* of everything a press can change */
    void (*gather)(void);                 /* what the game draws of it */
} BarBattle;

extern const BarBattle skies_ship_bar; /* ship_bar.c */

extern BattleBar skies_bar;
extern BarGoal skies_bar_goal;
extern int skies_bar_back_asked;
extern float skies_bar_x, skies_bar_y; /* the pointer */

int skies_bar_inside(const BarRect *r, float x, float y);
void skies_bar_start_again(void);
int skies_bar_lost(const char *why); /* gives the order up; 0 */
void skies_bar_clear_rows(void);
void skies_bar_add_row(int id, int active, int element, int number, const char *name);
void skies_bar_lay_list(float x, float foot, float wide, int most); /* the open list, its lower edge at foot */
int skies_bar_rows_shown(int most, int by_finger);
void skies_bar_scroll(void);
void skies_bar_point_rows(void);
int skies_bar_row_at(float x, float y);
int skies_bar_tile_at(float x, float y);
unsigned int skies_bar_mark(const int *parts, int count);

/* The theme has pictures for the commands and guns: the game's aren't drawn. */
extern int skies_bar_own_icons;
void skies_bar_art(int kind, int id, BarRect at, float bright);
void skies_bar_held_art(int kind, int id); /* the dragged command's */
#define BAR_GAP 4.0f
