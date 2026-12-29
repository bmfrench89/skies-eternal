/*
 * The field menu as the regression bot reads it (docs/bot.md, "Healing between fights" and
 * "Dressing the party"; src/devtools/heal_driver.c): a typed view of the open menu, the best
 * cure the party has, and the best piece of gear nobody wears yet. Nothing here writes to the
 * game.
 */

#ifndef SKIES_FIELD_MENU_ACCESS_H
#define SKIES_FIELD_MENU_ACCESS_H

enum { /* the menu's screens on the way to a cure or a piece of gear (field_menu_screen) */
    FIELD_MENU_PARTY = 1,
    FIELD_MENU_MEMBER = 3,  /* a member's page: items, magic, S-moves, equipment */
    FIELD_MENU_MAGIC = 5,
    FIELD_MENU_TARGET = 6,
    FIELD_MENU_ITEMS = 7,
    FIELD_MENU_GEAR = 8,    /* a member's weapon, armor and accessory */
    FIELD_MENU_GEAR_LIST = 9, /* what they could wear in one of the three */
    FIELD_MENU_SMOVES = 10  /* a member's S-moves, where Moonberries teach the next */
};

enum { FIELD_MENU_KIND_ITEM = 0, FIELD_MENU_KIND_MAGIC = 1, FIELD_MENU_KIND_SMOVES = 2, FIELD_MENU_KIND_GEAR = 3 }; /* the member page's entries */
enum { FIELD_MENU_WEAPON, FIELD_MENU_ARMOR, FIELD_MENU_ACCESSORY }; /* the gear screen's */

typedef struct FieldMenuView {
    int open;     /* from the press that opens it until the field is back */
    int ready;    /* the screen takes input */
    int screen;
    int member;   /* the party screen's cursor: the party slot whose page is open */
    int kind;     /* the member page's cursor */
    int element;  /* the magic screen's column and row */
    int spell_row;
    int item_tab; /* the item screen's tab, page and row; in_rows once the cursor is in the list */
    int item_page;
    int item_row;
    int in_rows;
    int target;   /* the target screen's cursor, a party slot */
    int gear;     /* the gear screen's cursor, FIELD_MENU_WEAPON and so on */
    int gear_page; /* the gear list's page and row; in_element once a weapon is taken and the */
    int gear_row;  /* list asks for its Moon Stone */
    int in_element;
    int smove_row; /* the S-move screen's cursor; feeding once it asks whether to feed, and */
    int feeding;   /* feed_no with the cursor on No */
    int feed_no;
} FieldMenuView;

typedef struct FieldMenuCure {
    int kind;     /* FIELD_MENU_KIND_* */
    int id;       /* the spell or item */
    int caster;   /* magic: the party slot that casts it */
    int element;  /* magic: where the menu lists it */
    int row;
    int page;     /* items: the page it is on */
    int all;      /* it cures the whole party: no target to choose */
    int target;   /* else the party slot to aim at */
    int amount;   /* the HP it gives back; the MP, for field_menu_best_refill */
} FieldMenuCure;

typedef struct FieldMenuGear {
    int member;   /* the party slot to dress */
    int gear;     /* FIELD_MENU_WEAPON and so on */
    int id;       /* the item to put on, and the one it takes the place of, or -1 */
    int old;
    int page;     /* where the gear list has it */
    int row;
} FieldMenuGear;

typedef struct FieldMenuFeed {
    int member;   /* the party slot to feed */
    int row;      /* where the S-move screen has the next one it can teach */
    int cost;     /* the Moonberries that takes */
    int id;       /* the attacking S-move they are fed for, this one or a later one */
} FieldMenuFeed;

int field_menu_view(FieldMenuView *view);   /* 0 when the field has no menu task */
int field_menu_can_open(void);              /* the game would take the menu button now */
int field_menu_lowest_hp(void);             /* the worst-off member's HP, percent of full */
int field_menu_party_digest(void);          /* changes with anybody's HP and MP and the items held */
int field_menu_best_cure(int percent, FieldMenuCure *cure); /* 0 when nobody is under it, or nothing helps */
int field_menu_best_refill(int percent, FieldMenuCure *cure); /* an MP item for whoever is under it; 0 for none */
int field_menu_gear_digest(void);           /* changes with anything a party member wears */
int field_menu_better_gear(FieldMenuGear *gear); /* the first piece that beats what is worn; 0 for none */
void field_menu_favour(int id);              /* the accessory everyone who can is to wear, 0 for none */
int field_menu_fed(void);                   /* the Moonberries the party's members have had */
int field_menu_next_feed(FieldMenuFeed *feed); /* whom to feed next; 0 when it buys no stronger attack */

#endif
