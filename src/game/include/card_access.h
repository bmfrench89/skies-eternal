/*
 * The memory card menu as the regression bot reads it (docs/bot.md, "Phase 4";
 * src/devtools/save_driver.c): a typed view of the save menu while it is open. Nothing here
 * writes to the game. The states are the menu's own (docs/saves.md, "The save menu's
 * states").
 */

#ifndef SKIES_CARD_ACCESS_H
#define SKIES_CARD_ACCESS_H

enum {
    CARD_STATE_CHOOSE_CARD = 0x04,
    CARD_STATE_CARD_MESSAGE = 0x0B, /* no card, or one it can't use: A closes it */
    CARD_STATE_FILES = 0x09,
    CARD_STATE_YES_NO = 0x0F,
    CARD_STATE_WRITING = 0x14,
    CARD_STATE_SAVED = 0x15,        /* "Saving completed." */
    CARD_STATE_WRITE_FAILED = 0x17,
    CARD_STATE_FORMAT_YES_NO = 0x19,
    CARD_STATE_MESSAGE = 0x1B       /* until A or B */
};

typedef struct CardMenuView {
    int state;   /* CARD_STATE_*, or another that takes no input */
    int ready;   /* no panel of it is moving */
    int card;    /* the card slot its cursor is on: 0 slot A */
    int file;    /* the file, 0 to 6 on the page */
    int yes;     /* the yes/no cursor is on Yes */
    int status;  /* the file's: 0 empty, 1 a save, 2 damaged */
} CardMenuView;

int card_menu_view(CardMenuView *view); /* 0 unless the menu is open to save */
struct SkiesTask *card_menu_up(void);    /* the menu's task while it is open, to save or to load; 0 while it isn't */

#endif
