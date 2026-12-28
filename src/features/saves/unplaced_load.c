/*
 * A loaded save whose scene has no way to load (docs/saves.md, "Rooms without a save point").
 *
 * A scene's start script branches on variable 15, which holds where the player comes from: the
 * scene he left (route * 10 + letter: 331 for 33b), 10000 after a battle, 20000 after a load.
 * Most scenes have a branch for 20000, or one for anybody (tag -1). A room retail never lets
 * anybody save in needs neither, and some have neither: me033a's asks for 990, 331, 2050 and
 * six more, one after another. With --save-anywhere a save can be made there, and it loaded into a black
 * screen for good: nobody was placed, no camera was aimed, and the field menu still opened.
 *
 * So when a loaded scene has placed nobody by the time the player has control, and he stands on
 * nothing, the scene is entered again as if from one of the
 * scenes the script does ask for, first a neighbour on the same route: the game's own way in,
 * with its placement, camera, light and music. --load-where-saved then puts him on the saved
 * spot as in any other scene. When MAX_TRIES of them place nobody either (me106b's script has no
 * placement at all), he is put on the saved spot, on the floor found there. A save made at a save point
 * never gets here: its scene has the branch.
 */

#include "platform.h"

#include "../../game/include/main_mode.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MODULE "skies::save"
#define LOADED_FROM_SAVE 20000
#define FIRST_SPECIAL 10000 /* from here on variable 15 names no scene */
#define WORLD_MAP_ROUTE 99
#define FIELD_RUNNING 8     /* field_mode_machine's running state */
#define VARIABLE_15 0x5000000Fu
#define SETTLED 150         /* ticks of free control with nobody placed: me115b places him after 98 */
#define MAX_WAYS 32
#define MAX_TRIES 3

extern int32_t main_mode;
extern int32_t field_stage_requested;
extern int32_t screen_fading;
extern int32_t player_control_locked;
extern uint8_t *player_actor;   /* +0x38 its position */
extern uint8_t party_route[];   /* +0x04 the route, +0x08 its letter */
extern void script_set_variable15(int32_t value);
extern void warp_request_stage(char *name);
extern uint8_t field_persistent_state[]; /* +0x38 the saved pose, as restored from the image */
extern int skies_load_where_saved_again(int from);
extern int skies_load_place_at(const float spot[3], int32_t heading);
extern int skies_load_player_grounded(void);

#include "../savestate/kept_begin.h" /* save states keep a load of the game's under way */
static int watching; /* a save was loaded and its scene has placed nobody yet */
static int route;
static int letter;
static int ways[MAX_WAYS]; /* the scenes its script knows a way in from */
static int way_count;
static int waited;
static int tries;
static float saved_spot[3];
static int32_t saved_heading;
#include "../savestate/kept_end.h"

static int current_route(void) {
    int32_t value;
    memcpy(&value, party_route + 4, sizeof(value));
    return value;
}

/* Called by save_restore_game_from_image once it has restored the image. */
void skies_unplaced_load_arm(void) {
    route = current_route();
    letter = party_route[8];
    way_count = 0;
    waited = tries = 0;
    memcpy(saved_spot, field_persistent_state + 0x38, sizeof(saved_spot));
    memcpy(&saved_heading, field_persistent_state + 0x48, sizeof(saved_heading));
    watching = route != WORLD_MAP_ROUTE;
}

/* Called by player_apply_route_command when a scene places the player. */
void skies_unplaced_load_placed(void) { watching = 0; }

/* A scene the script knows a way in from: those on the loaded scene's route come first. */
static void add_way(int from) {
    int at, near = from / 10 == route, i;

    if (from < 10 || from >= FIRST_SPECIAL || way_count == MAX_WAYS) {
        return;
    }
    for (i = 0; i < way_count; i++) {
        if (ways[i] == from) {
            return;
        }
    }
    for (at = 0; at < way_count && (!near || ways[at] / 10 == route); at++) {
    }
    memmove(ways + at + 1, ways + at, (size_t)(way_count - at) * sizeof(ways[0]));
    ways[at] = from;
    way_count++;
}

/* Called by script_eval_expression when it compares variable 15 with a value (== or !=): me033a
 * asks for one scene after another that way. */
void skies_unplaced_load_compared(uint32_t left, uint32_t right) {
    if (watching && left == right && left == LOADED_FROM_SAVE) {
        watching = 0; /* it has a branch for a load, which may take its time to place him */
        return;
    }
    if (watching && tries == 0 && (left == LOADED_FROM_SAVE || right == LOADED_FROM_SAVE)) {
        add_way((int)(left == LOADED_FROM_SAVE ? right : left));
    }
}

/* Called by script_cmd_switch when a tag is the key. */
void skies_unplaced_load_branch(const uint32_t *expression, uint32_t key) {
    if (expression[0] == VARIABLE_15 && key == LOADED_FROM_SAVE) {
        watching = 0;
    }
}

/* Called by script_cmd_switch when no tag is the key: `expression` is the key's first word,
 * `table` the {tag, offset} pairs. */
void skies_unplaced_load_no_branch(const uint32_t *expression, const uint32_t *table, uint32_t count, uint32_t key) {
    uint32_t i;

    if (!watching || tries != 0 || expression[0] != VARIABLE_15 || key != LOADED_FROM_SAVE) {
        return;
    }
    for (i = 0; i < count; i++) {
        if (table[2 * i] < FIRST_SPECIAL) {
            add_way((int)table[2 * i]);
        }
    }
}

/* Once a frame (the VI boundary). */
void skies_unplaced_load_poll(unsigned int frame) {
    char name[16];
    float position[3];
    int from;

    if (!watching || main_mode != MAIN_MODE_FIELD || main_mode_states[MAIN_MODE_FIELD] != FIELD_RUNNING) {
        return;
    }
    if (current_route() != route || party_route[8] != letter) {
        watching = 0;
        return;
    }
    if (player_actor == NULL || player_control_locked != 0 || screen_fading != 0) {
        waited = 0;
        return;
    }
    memcpy(position, player_actor + 0x38, sizeof(position));
    if (position[0] != 0.0f || position[1] != 0.0f || position[2] != 0.0f || skies_load_player_grounded()) {
        watching = 0; /* placed some other way */
        return;
    }
    if (++waited < SETTLED) {
        return;
    }
    waited = 0;
    if (way_count == 0 || tries == MAX_TRIES) {
        watching = 0;
        if (skies_load_place_at(saved_spot, saved_heading)) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the loaded scene %d%c placed nobody; put on the saved spot",
                      frame, route, letter);
        } else {
            skies_log(SKIES_LOG_WARNING, MODULE,
                      "frame %u: the loaded scene %d%c placed nobody, and there is no floor at the saved spot", frame,
                      route, letter);
        }
        return;
    }
    tries++;
    from = ways[0];
    memmove(ways, ways + 1, (size_t)--way_count * sizeof(ways[0]));
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the loaded scene %d%c has no way to load; entering it as from %d%c",
              frame, route, letter, from / 10, 'a' + from % 10);
    snprintf(name, sizeof(name), "me%03d%c.sct", route, letter);
    warp_request_stage(name);
    script_set_variable15(from);
    field_stage_requested = 1;
    skies_load_where_saved_again(from);
}
