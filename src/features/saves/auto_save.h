#ifndef SKIES_AUTO_SAVE_H
#define SKIES_AUTO_SAVE_H

/* Automatic saves (auto_save.c): what it uses of the saves and the save states, and what they and
 * the game call of it. */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Top of the main loop, once a tick. */
void skies_auto_save_poll(void);
/* The player saved in the game: the next automatic one is a few minutes off. */
void skies_auto_save_restart(void);

/* save_anywhere.c: why the player cannot save now, or NULL where the field menu could open. */
const char *skies_save_anywhere_refusal(void);

/* save_files.c: writes a save (0x6000 bytes, as the card has it) over the oldest of the three
 * automatic files. Returns 0, having logged why, when it cannot. */
int skies_save_files_write_automatic(const uint8_t *file);
/* The card menu's calls (src/game/menus), here for the tests. */
void skies_save_files_menu_opened(int to_load);
void skies_save_files_choose_page(int channel);
int skies_save_files_flip(void);
unsigned int skies_save_files_number(unsigned int slot);
unsigned int skies_save_files_row_number(unsigned int slot);
const char *skies_save_files_page_label(void);
void skies_save_files_note_slot(int slot, const uint8_t *image);
const signed char *skies_save_files_place(unsigned int slot, const signed char *name);

/* save_state_area.c: the place name's index for where the ship is on the world map, or -1; and the
 * place of a scene by its route, its letter and the story's flags (event_flag_bits), or NULL. */
int skies_state_region(void);
const char *skies_state_scene_place(int route, char letter, const uint32_t *flags);

/* dialogue_log.cpp: a save is gone, and its dialogue log with it (its image in host order). */
void skies_dialogue_log_forget(const uint8_t *image);

#ifdef __cplusplus
}
#endif

#endif
