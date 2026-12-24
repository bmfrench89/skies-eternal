/*
 * The ship battle's menu record ship_battle_menu (0x20 bytes, .bss, retail layout): the
 * command entry menu's state byte, the member being entered and the command chosen, six
 * page bytes, the message flag, the list task's guest address and the spirit points left
 * (ship_command_entry_menu; ship_party_menu_drop_list_task clears the task,
 * ship_menu_record_reset zeroes the record).
 */

#ifndef SKIES_SHIP_MENU_H
#define SKIES_SHIP_MENU_H

#include "guest.h"

typedef struct ShipBattleMenu {
    signed char state;
    unsigned char pad_01;       /* the page's step: each command's handler keeps its own there */
    signed char member;
    signed char command;
    signed char page_04;        /* the gun chosen (ship_command_menu_special_move) */
    signed char page_05;        /* the list's tab: the element, or 0 ship items and 1 items */
    signed char page_06;        /* its page */
    signed char page_07;        /* its cursor */
    signed char page_08;        /* the round chosen */
    signed char page_09;        /* and the last one */
    signed char message;
    signed char flag_0b;
    GuestPtr task;
    unsigned char pad_10[6];    /* the list's entries, a signed byte each */
    short points;
    short value_18;
    short value_1a;
    short value_1c;
    short value_1e;
} ShipBattleMenu;

_Static_assert(__builtin_offsetof(ShipBattleMenu, points) == 0x16, "the points left are retail +0x16");
_Static_assert(sizeof(ShipBattleMenu) == 0x20, "the menu record is 0x20 retail bytes");

#endif
