/*
 * The mouse in the game's own menus (menu_click.c; docs/controls.md, "A click"): the field menu, shops, the
 * save menu and the title's lines.
 */
#pragma once

struct PADStatus;

/* What the mouse adds to controller 1 in a menu: the buttons, 0 for none, or -1 when no menu is up (or it is
 * off). `which` is SKIES_CLICK_LEFT or _RIGHT (mouse.h), 0 for no click, at `across` and `down` the picture;
 * `notches` the wheel's. */
int skies_menu_click_pad(struct PADStatus *pad, int on, int which, float across, float down, int notches);
