/*
 * The live step's hooks in the game's movement (src/features/graphics/live_step.c,
 * the development notes, "The next tick, early"). Off by default: skies_live_step
 * stays 0 and each hook is one load and one branch. They read; they change nothing.
 */
#ifndef SKIES_LIVE_HOOKS_H
#define SKIES_LIVE_HOOKS_H

#include "field_actor.h"

extern int skies_live_step;

/* field_ship_motion_step_sway: the ship is about to be drawn, at the place and angles it holds
 * now (the bank already added to its heading). */
void skies_live_ship_drawn(const FieldActor *ship);
/* field_ship_route_update: the player steered the ship this tick, and it stands where the next
 * tick will draw it. freely: the steps after the steering (walls, solid volumes, the test of
 * whether it may be there) left it where the steering put it. */
void skies_live_ship_stepped(FieldActor *ship, int freely);

/* The same for the player on foot (player_change.c).
 * player_object_draw_with_follower: the player is about to be drawn where he stands. */
void skies_live_walker_drawn(const FieldActor *player);
/* player_stick_move_pitched: the stick moves him this tick. */
void skies_live_walker_stick(const FieldActor *player);
/* field_player_volume_push: his step is over. freely: no solid volume pushed him. */
void skies_live_walker_stepped(FieldActor *player, int freely);

/* player_object_draw_with_follower: his shadow is about to be drawn (1), and was (0). */
void skies_live_walker_shadow(int drawing);

/* A live battle's leader (--live-battles).
 * battle_character_draw_and_advance: the character of a battle slot is about to be drawn by its
 * task, at `at` and turned by `angles` (x, y and z, turned in the order z, y, x). */
void skies_live_fighter_drawn(int slot, const float *at, const int *angles);
/* battle_effect_attachment_matrix_create, battle_command_charashadow_task: what the running task
 * draws hangs from this character's task from here on (a weapon in the hand, the shadow). */
void skies_live_fighter_carries(const void *character_task);

#endif
