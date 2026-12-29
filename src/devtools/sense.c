/*
 * The bot's reading of the game each frame (docs/bot.md): one place that says where the
 * player is, whether they have free control, and what the screen waits for, so the
 * pilot (pilot.c), the explorer (explore.c) and the autopilot's tour (autopilot.c) agree.
 * Split out of pilot.c (2026-12-21); events.c keeps its own copy of the action class for
 * its trace lines.
 *
 * It only reads: it never writes game state or draws from the game's random stream.
 */

#include "bridge.h"
#include "platform.h"

#include <math.h>
#include <string.h>

extern int main_mode;                 /* main mode: 3 title, 6 field, 7 battle, 9 credits */
extern int player_control_locked;     /* 1 while the player has no free control */
extern int task_index_limit;          /* the scheduler's limit: 0x7FFFFFFF when free */
extern unsigned char *player_actor;   /* the player actor */
extern short dialog_window_state;     /* the dialog window's state: 2 to 7 while it shows; 4 a page, 6 a choice */
extern unsigned char event_flag_bits[]; /* the script's flags, in words */
extern unsigned char party_route[];   /* the route: number +0, word +4, letter +8 */
unsigned char *skies_events_window(void); /* events.c: the dialog window's block while it shows */

int skies_sense_route_number(void) {
    int number;
    memcpy(&number, party_route, sizeof(number));
    return number;
}

/* 0x63 the world map, 500 and up a ship battle. */
int skies_sense_route_word(void) {
    int word;
    memcpy(&word, party_route + 4, sizeof(word));
    return word;
}

/* The route's letter (a char), 0 or a space for none. */
int skies_sense_route_letter(void) {
    return (signed char)party_route[8];
}

/* The player's position on the ground plane; 0 when there is no player, or a map load
 * left FLT_MAX there. */
int skies_sense_player_xz(float *x, float *z) {
    float position[3];
    if (player_actor == NULL) {
        return 0;
    }
    memcpy(position, player_actor + 0x38, sizeof(position));
    if (fabsf(position[0]) > 1e6f || fabsf(position[2]) > 1e6f) {
        return 0;
    }
    *x = position[0];
    *z = position[2];
    return 1;
}

/* The player's height (+0x3C); NAN without a player. */
float skies_sense_player_y(void) {
    float y;
    if (player_actor == NULL) {
        return NAN;
    }
    memcpy(&y, player_actor + 0x3C, sizeof(y));
    return y;
}

/* The class of the player's action state (+0x170): 0 the ground, 1 a ladder (5 to 9), 2 a
 * rope (10 to 14), 3 bars (15 to 20); -1 without a player. */
int skies_sense_action_class(void) {
    unsigned short state;
    if (player_actor == NULL) {
        return -1;
    }
    memcpy(&state, player_actor + 0x170, sizeof(state));
    return state >= 5 && state <= 9 ? 1 : state >= 10 && state <= 14 ? 2 : state >= 15 && state <= 20 ? 3 : 0;
}

/* Whether the stick's x is turned round for walking: event flag 0x423, which the Great Silver
 * Shrine's maps (28) set where the player walks upside down (player_stick_move_pitched). */
int skies_sense_stick_mirrored(void) {
    unsigned int flags;
    memcpy(&flags, event_flag_bits + 0x84, sizeof(flags));
    return (flags & 0x10000000) != 0;
}

int skies_sense_window_state(void) {
    return dialog_window_state;
}

/* The dialog window shows a page that waits for the confirm button (not timed, not a pause). */
int skies_sense_window_waits(void) {
    unsigned short flags;
    unsigned char *block = skies_events_window();
    if (dialog_window_state != 4 || block == NULL) {
        return 0;
    }
    memcpy(&flags, block, sizeof(flags));
    return (flags & 0x50) == 0;
}

/* Free control: the field, the no-control flag clear, the scheduler not frozen, no dialog
 * window, and a player with a real position. */
int skies_sense_free_control(void) {
    int window = dialog_window_state;
    float x, z;
    return main_mode == 6 && player_control_locked == 0 && task_index_limit == 0x7FFFFFFF &&
           !(window >= 2 && window < 8) && skies_sense_player_xz(&x, &z);
}
