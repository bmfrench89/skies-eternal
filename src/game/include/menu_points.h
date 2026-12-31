/*
 * What a click in a menu points at (docs/controls.md, "A click"; src/features/controls/menu_click.c):
 * the field menu, a shop, the save menu and the title's two lines, by the places their own drawers
 * put things. A click becomes a spot, and the spot is asked at each read of the controller for the
 * next button toward it, from where the menu's cursor is by then. Nothing here writes to the game.
 */

#ifndef SKIES_MENU_POINTS_H
#define SKIES_MENU_POINTS_H

/* A place on the screen, in the game's 640x480. With --widescreen, menus drawn against an edge are
 * outside the middle 640: `out` is by how much (0 without it, or in a 4:3 frame). */
typedef struct MenuPoint {
    float x, y;
    float out;
} MenuPoint;

enum { MENU_NONE, MENU_FIELD, MENU_SHOP, MENU_CARD, MENU_TITLE };

typedef struct MenuSpot {
    int menu;    /* MENU_*, */
    int screen;  /* and its screen: the spot is lost when either has changed */
    int part;    /* what of it (menu_points.c) */
    int index;   /* the line or tab */
    int from;    /* where the cursor was, for a page turned */
    unsigned short button; /* one press is all it takes; 0 to walk there */
} MenuSpot;

#define MENU_SPOT_LAST 0x10000 /* with a button: the spot's last press */
#define MENU_SPOT_LOST (-1)    /* the menu is elsewhere, or the line can't be reached */

/* The menu that is up, MENU_NONE for none. */
int menu_points_open(void);
/* Whether it takes input now. */
int menu_points_ready(void);
/* What is at a place, 0 for nothing. Only while the menu takes input. */
int menu_points_at(const MenuPoint *at, MenuSpot *spot);
/* The next button toward a spot (with MENU_SPOT_LAST), 0 to wait for the menu, or MENU_SPOT_LOST. */
int menu_points_toward(const MenuSpot *spot);

#endif
