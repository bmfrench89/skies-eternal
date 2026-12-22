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
#define SKIES_BATTLE_RUN 6 /* its place on the wheel */

typedef struct BattleButton {
    unsigned int bit; /* PAD_BUTTON_ */
    int control;      /* SKIES_CONTROL_ */
    int command;      /* its place on the wheel, or -1, and then: */
    unsigned int original; /* the console's button for what it does */
} BattleButton;

extern const BattleButton skies_battle_button_table[SKIES_BATTLE_BUTTONS];

typedef struct BattleWheel {
    float x[SKIES_BATTLE_COMMANDS], y[SKIES_BATTLE_COMMANDS]; /* each gear's middle, 640x480 */
    int ready[SKIES_BATTLE_COMMANDS];
    float shift;   /* how far the wide frame moves the wheel to its edge */
    int selection; /* or -1 mid-turn */
    int special;   /* Vyse's special commands have Run's place */
    int back;      /* there is a member to go back to */
    int colour;    /* there is a second weapon colour */
} BattleWheel;

const BattleWheel *skies_battle_buttons_shown(void);

#ifdef __cplusplus
}
#endif
