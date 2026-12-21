/*
 * The cheats menu's Items and Party pages (cheat_editor.cpp), which cheat_menu.cpp opens
 * from its Tools page. _open shows a page (the warning first, the first time in a run);
 * _press takes a frame's presses and held buttons and returns false when B or Y goes back
 * to the Tools page; _frame makes the queued changes at the VI frame boundary; _draw draws
 * the page inside the menu's window, in its two colours.
 */
#ifndef SKIES_CHEAT_EDITOR_H
#define SKIES_CHEAT_EDITOR_H

#include <cstdint>

struct ImVec4;

enum { kCheatEditorItems, kCheatEditorParty };

void cheat_editor_open(int page);
bool cheat_editor_press(uint16_t pressed, uint16_t held, unsigned int frame);
void cheat_editor_frame();
void cheat_editor_draw(const ImVec4 &chosen, const ImVec4 &plain);

#endif
