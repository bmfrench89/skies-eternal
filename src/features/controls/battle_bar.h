/*
 * The battle bar (docs/controls.md, "The battle bar"): what battle_bar.c, which works it, and
 * battle_bar_draw.cpp and the battle's wheel task (party_hud.c), which draw it, share. The rest of
 * the port sees only platform.h's part.
 *
 * Places are in the game's units: the 640x480 screen, its middle at 320, which a wide picture
 * passes on both sides.
 */
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define BAR_TILES 7
#define BAR_PARTY 4
#define BAR_SLOTS 12
#define BAR_ROWS 7      /* the most rows the list shows at once */
#define BAR_LIST 120    /* and the most it holds: the hold's items and the bag's */
#define BAR_GUNS 4      /* a ship's, its special cannon aside */
#define BAR_ROUNDS 8    /* the turn grid's: this turn's and the next's */

typedef struct BarRect {
    float x, y, w, h;
} BarRect;

typedef struct BarRow {
    int id;
    int active;
    int element; /* a spell's colour, 0 to 5, or -1 */
    int number;  /* the Spirit it costs, or how many there are; -1 for none */
    char name[56];
} BarRow;

/* What is being chosen. */
enum { BAR_TOP, BAR_LISTED, BAR_AIMING, BAR_ROUND, BAR_LAST };

typedef struct BattleBar {
    float left, right, top; /* the picture's sides, and the bar's upper edge (the picture's lower one with `sides`) */
    int sides;              /* on foot: the party at the left and the commands at the right, with no bar */
    float field_left, field_right; /* where the fighters stand: the picture, or between those */
    int stage;              /* BAR_TOP and on */
    int member;             /* who chooses */
    int touch;              /* a finger has it: no key labels, no hover */
    int special;            /* Vyse's special commands have Run's place */

    int ship;               /* a ship battle's */
    int message;            /* the game has a message up in the bar's place: a click shuts it */

    BarRect tile[BAR_TILES];
    int tile_there[BAR_TILES]; /* no special cannon, or no crew command, yet: 0 */
    int tile_ready[BAR_TILES];
    int tile_hot; /* under the pointer, or -1 */
    int tile_on;  /* the one that is open, or -1 */

    BarRect party[BAR_PARTY];
    int party_there[BAR_PARTY];

    int back, weapon; /* shown */
    BarRect back_box, weapon_box;
    int back_hot, weapon_hot;
    int colour; /* the weapon's */

    BarRect list;     /* its panel; no width while it is shut */
    BarRect row[BAR_ROWS];
    int shown;        /* the most rows there is room for */
    int rows, first;  /* how many there are, and the first one shown */
    int row_hot, row_on; /* in the whole list, or -1 */
    BarRow entry[BAR_LIST];
    char help[200];   /* the hot row's */

    int target[BAR_SLOTS];       /* can be picked now */
    int target_there[BAR_SLOTS]; /* stands in the picture, at: */
    float target_x[BAR_SLOTS], target_top[BAR_SLOTS], target_foot[BAR_SLOTS], target_r[BAR_SLOTS];
    int target_hot; /* a slot, or -1 */

    BarRect gun[BAR_GUNS];
    int gun_there[BAR_GUNS], gun_ready[BAR_GUNS], gun_kind[BAR_GUNS], gun_cost[BAR_GUNS];
    char gun_name[BAR_GUNS][24];
    int gun_hot, gun_on;            /* or -1 */

    BarRect round[BAR_ROUNDS];      /* each round's column of the game's grid */
    BarRect cell[BAR_ROUNDS];       /* and the member's square in it */
    int round_open[BAR_ROUNDS];     /* can be picked now */
    int round_hot, round_from;      /* the first round of a gun that runs on, or -1 */
    char order[64];                 /* what is being given a round */

    BarRect held; /* where the picture of a dragged command goes; no width when none is */
} BattleBar;

extern const int skies_bar_tile_command[BAR_TILES];      /* each tile's place on the wheel */
extern const int skies_ship_bar_tile_command[BAR_TILES]; /* and on a ship battle's */

/* The bar while it stands in for the wheel, else NULL. */
const BattleBar *skies_battle_bar_shown(void);

/* How far a camera's hole or a round corner reaches in from the picture's sides, in the same units
 * (battle_bar_events.c). */
void skies_bar_safe_sides(float *left, float *right);

/* The hand, in the same units (battle_bar_events.c). */
void skies_bar_mouse_moved(float x, float y, float far);
void skies_bar_mouse_pressed(float x, float y, int right);
void skies_bar_mouse_released(float x, float y);
void skies_bar_wheel(float rows);            /* down the list */
int skies_bar_wake_pad(void);
int skies_bar_finger_down(float x, float y); /* 0 when it only brought the bar back */
void skies_bar_finger_moved(float x, float y);
void skies_bar_finger_up(int lifted);        /* 0: taken away */
void skies_bar_number(int number);           /* the keys 1 to 9 and 0, from 0 */
void skies_bar_back(void);
void skies_bar_controller(void);             /* a controller, or a key that stands for one */

#ifdef __cplusplus
}
#endif
