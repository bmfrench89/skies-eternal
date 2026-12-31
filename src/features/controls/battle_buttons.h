/*
 * Battle buttons (docs/controls.md, "Battle buttons"): what battle_buttons.c, which reads them,
 * and battle_buttons_draw.cpp, which shows them, share. The game's side is in platform.h.
 */
#pragma once

#include "controls.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SKIES_BATTLE_COMMANDS 7
#define SKIES_BATTLE_BUTTONS 9
#define SKIES_SHIP_COMMANDS 8
#define SKIES_SHIP_BUTTONS 8
#define SKIES_WHEEL_GEARS 8 /* the most a wheel has: the ship battle's */
#define SKIES_BATTLE_RUN 6 /* its place on the wheel */

typedef struct BattleButton {
    unsigned int bit; /* PAD_BUTTON_ */
    int control;      /* SKIES_CONTROL_ */
    int command;      /* its place on the wheel, or -1, and then: */
    unsigned int original; /* the console's button for what it does */
} BattleButton;

extern const BattleButton skies_battle_button_table[SKIES_BATTLE_BUTTONS];
extern const BattleButton skies_ship_button_table[SKIES_SHIP_BUTTONS];

#define SKIES_ROUND_BUTTONS 4 /* the D-pad's, for the ship battle's grid */
#define SKIES_GRID_ROUNDS 8   /* the most the grid shows: two turns of four */

typedef struct BattleWheel {
    const BattleButton *buttons; /* this wheel's */
    int button_count;
    int ship;                                         /* the ship battle's wheel */
    int count;                                        /* its places */
    float x[SKIES_WHEEL_GEARS], y[SKIES_WHEEL_GEARS]; /* each gear's middle, 640x480 */
    int ready[SKIES_WHEEL_GEARS];
    int there[SKIES_WHEEL_GEARS]; /* the gear is on the wheel at all */
    float shift;   /* how far the wide frame moves the wheel to its edge */
    int selection; /* or -1 mid-turn */
    int special;   /* Vyse's special commands have Run's place */
    int back;      /* there is a member to go back to */
    int colour;    /* there is a second weapon colour */
} BattleWheel;

const BattleWheel *skies_battle_buttons_shown(void);

typedef struct BattleGrid {
    int member;      /* the grid's row */
    int first, last; /* the rounds the command being placed covers now */
    int shown;
    const BattleButton *buttons[SKIES_GRID_ROUNDS]; /* what places it in each round, or NULL */
} BattleGrid;

const BattleGrid *skies_battle_buttons_grid(void);

/* A command's name in the game's language, by its place on the wheel, or one of these. */
#define SKIES_WORD_SPECIAL 7
#define SKIES_WORD_BACK 8
#define SKIES_WORD_WEAPON 9
const char *skies_battle_word(int which);
const char *skies_ship_word(int place); /* a ship battle's, by its place on the wheel */

#ifdef __cplusplus
}
#endif
