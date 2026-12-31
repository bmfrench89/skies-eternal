/*
 * card_access: the save menu's view for the regression bot (card_access.h), as
 * battle_access.c is the battle menu's. Not a retail function; it reads the menu's payload
 * (card_menu.h) and writes nothing of the game's.
 */

#include "card_menu.h"
#include "card_access.h"
#include "task.h"

extern int card_menu_any_display_animating(SkiesTask *task);

static SkiesTask *open_menu; /* the menu's task while it is open to save, */
static SkiesTask *open_any;  /* and to save or load */

/* card_menu_open_to_save has made the menu, or card_menu_state_close is ending it (0). */
void card_menu_note(SkiesTask *task) {
    open_menu = open_any = task;
}

/* card_menu_open_to_load has made it. */
void card_menu_note_load(SkiesTask *task) {
    open_any = task;
}

/* The menu's task while it is up, 0 while it isn't (menu_points.c). */
SkiesTask *card_menu_up(void) {
    return open_any;
}

int card_menu_view(CardMenuView *view) {
    const CardMenu *menu;

    if (open_menu == 0) {
        return 0;
    }
    menu = CARD_MENU(open_menu);
    view->state = open_menu->state;
    view->ready = view->state > 3 && view->state < 0x1C && card_menu_any_display_animating(open_menu) == 0;
    view->card = menu->channel_04;
    view->file = menu->slot_07;
    view->yes = menu->cursor_08 == 0;
    view->status = menu->slot_07 < 7 ? menu->slots_20[menu->slot_07].status_00 : 0;
    return 1;
}
