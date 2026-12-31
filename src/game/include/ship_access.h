/*
 * The ship battle's game-state interface (the development notes, "Add-ons move behind
 * three small seams"), as battle_access.h is the battle's: typed calls over a ship battle's
 * command menu, its rounds and the two ships, for the regression bot (docs/bot.md, "Phase
 * 4"; src/devtools/ship_driver.c and ship_watch.c). Nothing here writes to the game.
 *
 * A turn has a round for each member of the crew at the guns (ship_rounds). Each member in
 * turn (0 to 3, their place in the order) gives one command and picks the round it plays
 * in; a secondary cannon goes on to a last round, a torpedo lands in a later one, and
 * either can run into the next turn, so rounds are counted from 0, this turn's first, up to
 * 2 * ship_rounds() - 1.
 *
 * Plain C types only: the header is included by the game code (with the prelude) and by the
 * port's runtime (with aurora's headers).
 */

#ifndef SKIES_SHIP_ACCESS_H
#define SKIES_SHIP_ACCESS_H

/* The command wheel's places, top to bottom (ship_command_entry_menu, state 6). */
enum {
    SHIP_WHEEL_RUN = 0,
    SHIP_WHEEL_ITEMS = 1,
    SHIP_WHEEL_GUARD = 2,
    SHIP_WHEEL_ATTACK = 3,  /* where it starts for each member */
    SHIP_WHEEL_MAGIC = 4,
    SHIP_WHEEL_FOCUS = 5,
    SHIP_WHEEL_SPECIAL = 6, /* the special cannon, in a C! round */
    SHIP_WHEEL_CREW = 7,    /* a crew member's own command, each once a battle */
    SHIP_WHEEL_PLACES = 8
};

/* A card's kind: what a command is once it is on the grid (ship_command_window, ShipTableCard). */
enum {
    SHIP_CARD_NONE = -1,
    SHIP_CARD_RUN = 0,
    SHIP_CARD_SHIP_ITEM = 1, /* ids 0x1E0 to 0x1FD */
    SHIP_CARD_ITEM = 2,      /* ids 0xF0 to 0x13F */
    SHIP_CARD_GUARD = 3,
    SHIP_CARD_CANNON = 4,    /* ids 0 to 3 the ship's guns, 4 the special cannon */
    SHIP_CARD_MAGIC = 5,     /* spell ids 0 to 0x23 */
    SHIP_CARD_FOCUS = 6,
    SHIP_CARD_CREW = 7       /* crew ids 0 to 21 */
};

#define SHIP_MEMBERS 4
#define SHIP_CANNONS 5
#define SHIP_CANNON_SPECIAL 4
#define SHIP_CREW_COUNT 22

/* A cannon's kind: when its shot scores (docs/game/ship-battles.md, "four timings"). */
enum { SHIP_CANNON_MAIN = 0, SHIP_CANNON_SECONDARY = 1, SHIP_CANNON_TORPEDO = 2, SHIP_CANNON_KIND_SPECIAL = 3 };

/* The part of the command menu that has the input. */
enum {
    SHIP_MENU_NONE,
    SHIP_MENU_WHEEL,
    SHIP_MENU_CANNONS,    /* the cursor is the gun, 0 to 3 */
    SHIP_MENU_MAGIC,      /* the tab is the element, the ids spells */
    SHIP_MENU_ITEMS,      /* the tab is 0 ship items, 1 items; cursor -1 its header, where left and right change it */
    SHIP_MENU_CREW,       /* the ids are crew members */
    SHIP_MENU_ROUND,      /* the round the command plays in (or starts) */
    SHIP_MENU_LAST_ROUND, /* a secondary cannon's last round, or the one a torpedo lands in */
    SHIP_MENU_MESSAGE     /* a box that A, B, X or Y closes */
};

typedef struct ShipMenuView {
    int menu;      /* SHIP_MENU_* */
    int state;     /* the menu's state (ship_battle_menu +0) */
    int step;      /* its page's step (+1) */
    int ready;     /* it takes input this frame */
    int member;    /* who is choosing, 0 to 3 */
    int command;   /* the wheel's place */
    int cursor;    /* the list's entry */
    int tab, page;
    int round, last;
    int no_rounds; /* the message says no round is left for the member: the one before chooses again */
    int spirit;    /* the points left, this turn's commands so far taken off */
    int ids[6];    /* the list's entries, -1 for none */
} ShipMenuView;

int ship_battle_running(void);              /* a ship battle's route is on and its table is made */
int ship_menu_view(ShipMenuView *view);     /* 0 while no command is asked for */
int ship_rounds(void);                      /* a turn's rounds: the members */
int ship_round_open(int member, int kind, int id, int round); /* the command can start there */

/* What the member can choose now, and what it costs (-1 when they can't). */
int ship_can_cannon(int member, int cannon);
int ship_can_magic(int member, int spell);
int ship_can_item(int kind, int id);        /* 1 when one is left to use */
int ship_can_crew(int id);

int ship_last_round(int cannon, int first); /* the furthest round a gun started at `first` can go to */

/* What there is, whether it can be used now or not. */
int ship_cannon_kind(int cannon);           /* SHIP_CANNON_*, -1 with no gun there */
int ship_magic_known(int member, int spell); /* learned, and of use in a ship battle */
int ship_magic_element(int spell);
int ship_magic_cost(int spell);
int ship_crew_known(int id);                /* aboard, with a command, not used yet */
int ship_crew_cost(int id);
int ship_item_ids(int kind, int *ids, int maximum); /* the usable items carried */
int ship_item_held(int id);                         /* how many of a ship item are in the hold */

/* What the menus show of them, for the port's battle bar (src/features/controls/ship_bar.c): in the
 * game's own characters; NULL for none. `kind` is a card's, the ids as in a ShipCardView. */
const char *ship_command_name(int kind, int id);
const char *ship_command_help(int kind, int id);
int ship_cannon_cost(int cannon);       /* for one round of it, whether it can be paid or not; -1 with no gun there */
int ship_item_left(int kind, int id);   /* held, less those this turn's grid has already */
int ship_wheel_gear(int place);         /* 0 not on the wheel, 1 there but not to be chosen now, 2 ready (command_wheel.c) */
int ship_special_answers(void);         /* choosing the special cannon does more than buzz: its round, or a message */

/* The two sides: 0 the party's ship, 1 the enemy's. */
int ship_side_hp(int side, int *maximum);   /* the bar on screen, which sinks the ship; -1 for none */
int ship_side_id(int side);
const char *ship_side_name(int side);
int ship_spirit(int *maximum);
int ship_turn(void);                        /* ship_turn_counter: turns played */
int ship_round(void);                       /* ship_round_counter: rounds played, over the turns */

typedef struct ShipCardView {
    int kind;  /* SHIP_CARD_* */
    int who;   /* the member, or 0 for the enemy */
    int unit;  /* the gun: 0 to 4 */
    int id;    /* the spell, item or crew member; the gun for a cannon */
    int last;  /* the round it runs to or lands in */
} ShipCardView;

int ship_card_view(int side, int round, ShipCardView *view); /* what a round was dealt; 0 for no card */

/* What the turn being ordered has in store, as the grid's colours show the player: the figures
 * ship_card_damage_roll scales a round's shots by, in tenths. */
typedef struct ShipRoundView {
    int ours;        /* the party's damage */
    int theirs;      /* the enemy's */
    int ours_barred; /* the party's main guns (2) and secondary guns (1) cannot reach, whoever acts first */
    int theirs_barred;
    int theirs_safe; /* no gun the enemy has can reach: a torpedo and a special cannon are never barred */
} ShipRoundView;

int ship_round_view(int round, ShipRoundView *view); /* 0 for no such round */

/* What a command is worth, by the game's own formulas without their random spread. */
int ship_cannon_damage(int member, int cannon, int round); /* a shot scoring in that round, its chance to miss taken off */

/* What a spell, item or crew command does (SHIP_CARD_*, id), by the handler its effect code runs. */
enum {
    SHIP_EFFECT_OTHER,
    SHIP_EFFECT_REPAIR,  /* the party's ship gains HP: `amount` */
    SHIP_EFFECT_SPIRIT,  /* the crew gains Spirit: `amount` */
    SHIP_EFFECT_BOOST,   /* half as much again of attack and defence for some turns */
    SHIP_EFFECT_SHIELD   /* the enemy's cannon fire does nothing this round */
};
int ship_effect(int kind, int id, int *amount);
int ship_silenced(void);       /* the party's spells do nothing now, though the menu offers them */
int ship_boost_can_take(void); /* the party's ship has no boost now, and nothing keeps one off */

#endif
