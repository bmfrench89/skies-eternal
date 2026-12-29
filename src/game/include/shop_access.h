/*
 * The shop's Buy screens as the regression bot reads them (docs/bot.md, "Shopping";
 * src/devtools/shop_driver.c): a typed view of the shop while it is open. Nothing here writes
 * to the game. The screens are in docs/game/shops.md.
 */

#ifndef SKIES_SHOP_ACCESS_H
#define SKIES_SHOP_ACCESS_H

enum {
    SHOP_VIEW_WAITS, /* opening, paying or closing: takes no input */
    SHOP_VIEW_FIRST, /* Buy, Sell, Exit */
    SHOP_VIEW_LIST,  /* the goods */
    SHOP_VIEW_COUNT, /* how many */
    SHOP_VIEW_WEAR   /* "equip it now?" after gear or a ship part, which only A on its last row leaves */
};

#define SHOP_WEAR_DONE 4 /* that row; those above it are members, or the ship's places */

typedef struct ShopView {
    int where;     /* SHOP_VIEW_* */
    int state;     /* the screen, and its state in the low byte */
    int choice;    /* FIRST: 0 Buy, 1 Sell, 2 Exit */
    int page, row; /* LIST: the cursor, six rows to a page; WEAR: the row */
    int item;      /* COUNT: the item, */
    int count;     /* and how many so far */
} ShopView;

int shop_view(ShopView *view);                        /* 0 unless an item, weapon or ship shop is open */
int shop_view_goods(int item, int *page, int *row);   /* where the list has it; 0 when it cannot be bought here */
int shop_view_owned(int item);                        /* how many are in the bag */
int shop_view_most(int item);                         /* how many more the gold and the bag allow */

#endif
