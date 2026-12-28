/*
 * New Game+ (--new-game-plus, docs/new-game-plus.md): a new game that starts with the
 * characters, gear, items and gold of a save from the story's end, against enemies as strong
 * as the party. The option only puts the line on the title: a game begun so stays one, by a
 * tag in its save, with the option on or off.
 */
#ifndef SKIES_NEW_GAME_PLUS_H
#define SKIES_NEW_GAME_PLUS_H

struct SkiesBattleMember;

void skies_new_game_plus_enable(int on);
int skies_new_game_plus_offered(void); /* the option: the title shows the line */

/* The title: the line was picked (1) or another was (0). While it is picked, the load screen
 * takes a save's party in place of loading it. */
void skies_new_game_plus_pick(int on);
void skies_new_game_plus_note_slot(int slot, const unsigned char *image); /* as the load screen reads the saves */
int skies_new_game_plus_refuses(int slot);    /* 1, and says why, when that save can't start one */
int skies_new_game_plus_take(const unsigned char *image); /* 1 when the save was taken, not to be restored */
int skies_new_game_plus_taken(void);
void skies_new_game_plus_begin(void); /* a new game was cleared: give what was taken, or begin a plain one */

int skies_new_game_plus_carried(int member); /* joins as they were at the end, not with starting gear */
void skies_new_game_plus_enemy(struct SkiesBattleMember *member);
int skies_new_game_plus_exp(int exp, int so_far);

void skies_new_game_plus_stamp(unsigned char *image); /* the save's tag, and back */
void skies_new_game_plus_restore(const unsigned char *image);

/* The title's line (title_line.c); both alphas and `rgb` as title_submit_sprite takes them. */
void skies_new_game_plus_draw_line(float depth, float rgb, float alpha, int selected, float hand_alpha);
void skies_new_game_plus_bind(void);
extern int skies_sprite_new_game_plus; /* 1 while the line's "+" is drawn: sprite_draw_record uses our picture */

#endif
