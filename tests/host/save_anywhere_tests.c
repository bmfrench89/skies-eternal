/*
 * --save-anywhere (src/features/saves/save_anywhere.c): what L + R + Z and the second screen's
 * Save button ask of the game, on foot and on the world map. The game's own variables are made
 * up here; ship_update stands in for field_ship_route_update (player_ship.c), which takes the
 * button and starts the ship's panel.
 */

#include "../../src/features/saves/save_anywhere.c"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

PadRecord *pad_record_table[6];
uint8_t *ship_transition_task;
int32_t main_mode, save_requested, save_at_world_map, player_control_locked, player_input_diverted;
int32_t ship_menu_open_to_map, field_menu_allowed, screen_fading, encounter_gate, task_index_limit;
int32_t card_write_in_progress, reset_in_progress;
int main_mode_states[16];
uint8_t event_flag_bits[0x100], party_route[16];
int8_t script_byte_variables[0x100];
int32_t camera_kind_current(void) { return 0; }

static char logged[512];

void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) {
    va_list args;
    (void)level, (void)module;
    va_start(args, format);
    vsnprintf(logged, sizeof(logged), format, args);
    va_end(args);
}

static int failures;

#define CHECK(condition)                                                                                               \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            printf("line %d: %s (last logged: %s)\n", __LINE__, #condition, logged);                                   \
            failures++;                                                                                                \
        }                                                                                                              \
    } while (0)

static PadRecord pad;
static uint8_t save_task[0x40];

/* The player free on `route`, with nothing asked for. */
static void stand_on(int route) {
    memset(event_flag_bits, 0, sizeof(event_flag_bits));
    memset(&pad, 0, sizeof(pad));
    pad_record_table[0] = &pad;
    save_task[0x19] = 1;
    ship_transition_task = save_task;
    main_mode = MODE_FIELD;
    main_mode_states[MODE_FIELD] = FIELD_RUNNING;
    script_byte_variables[0x11] = 0;
    save_requested = 0;
    save_at_world_map = -1;
    player_control_locked = player_input_diverted = ship_menu_open_to_map = 0;
    screen_fading = encounter_gate = card_write_in_progress = reset_in_progress = 0;
    field_menu_allowed = 1;
    task_index_limit = NO_SCHEDULER_LIMIT;
    memcpy(party_route + 4, &(int32_t){route}, sizeof(int32_t));
    logged[0] = 0;
}

/* The ship's update of one frame: the panel's task, with Save chosen, if the button asked. */
static int ship_update(void) {
    if (!skies_save_anywhere_take_request()) {
        return 0;
    }
    player_input_diverted = 1;
    ship_menu_open_to_map = 2;
    return 1;
}

int main(void) {
    /* Off, neither asks for anything. */
    stand_on(4);
    CHECK(!skies_save_anywhere_ready() && !skies_save_anywhere_request(1) && save_requested == 0);
    pad.held_00 = COMBO;
    CHECK(!skies_save_anywhere_combo());
    skies_save_anywhere_poll(1);
    CHECK(save_requested == 0 && logged[0] == 0);
    pad.held_00 = 0;
    skies_save_anywhere_enable(1);

    /* On foot the button asks as a save point does, and the ship has nothing to take. */
    CHECK(skies_save_anywhere_ready() && skies_save_anywhere_request(2));
    CHECK(save_requested == 1 && save_at_world_map == 0 && !ship_update());

    /* On the world map it asks the ship's panel, once, and never the save task itself: that
     * one counts on the panel to hold the ship. */
    stand_on(WORLD_MAP_ROUTE);
    CHECK(skies_save_anywhere_ready() && skies_save_anywhere_request(3));
    CHECK(save_requested == 0 && save_at_world_map == -1);
    CHECK(ship_update() && !ship_update());
    logged[0] = 0;
    skies_save_anywhere_poll(4);
    CHECK(save_requested == 0 && logged[0] == 0);

    /* A frame without the ship's update: the request ends there, and does not open the panel
     * whenever the ship is next free. */
    stand_on(WORLD_MAP_ROUTE);
    CHECK(skies_save_anywhere_request(5));
    skies_save_anywhere_poll(6);
    CHECK(strstr(logged, "ignored") != NULL && !ship_update() && save_requested == 0);

    /* While something holds the game the button is dark, and does nothing. */
    stand_on(WORLD_MAP_ROUTE);
    task_index_limit = 3;
    CHECK(!skies_save_anywhere_ready() && !skies_save_anywhere_request(7) && !ship_update());
    stand_on(4);
    player_control_locked = 1;
    CHECK(!skies_save_anywhere_ready() && !skies_save_anywhere_request(8) && save_requested == 0);

    /* So it is while a battle is on its way, in the field's states 9 to 11. */
    for (int state = 9; state <= 11; state++) {
        stand_on(WORLD_MAP_ROUTE);
        main_mode_states[MODE_FIELD] = state;
        CHECK(!skies_save_anywhere_ready() && !skies_save_anywhere_request(8) && !ship_update());
        stand_on(4);
        main_mode_states[MODE_FIELD] = state;
        CHECK(!skies_save_anywhere_ready() && !skies_save_anywhere_request(8) && save_requested == 0);
    }

    /* And on the world map while the story leaves only To Bridge on the panel; elsewhere that
     * byte says nothing of saving. */
    stand_on(WORLD_MAP_ROUTE);
    script_byte_variables[0x11] = PANEL_BRIDGE_ONLY;
    CHECK(!skies_save_anywhere_ready() && !skies_save_anywhere_request(8) && !ship_update());
    stand_on(4);
    script_byte_variables[0x11] = PANEL_BRIDGE_ONLY;
    CHECK(skies_save_anywhere_ready());

    /* The three buttons on foot: one request a press. */
    stand_on(4);
    pad.held_00 = COMBO;
    skies_save_anywhere_poll(9);
    CHECK(save_requested == 1 && save_at_world_map == 0);
    save_requested = 0;
    skies_save_anywhere_poll(10);
    CHECK(save_requested == 0);

    /* And on the world map, where the ship's update has started the panel itself. */
    pad.held_00 = 0;
    skies_save_anywhere_poll(11);
    stand_on(WORLD_MAP_ROUTE);
    pad.held_00 = COMBO;
    CHECK(skies_save_anywhere_combo());
    player_input_diverted = 1;
    ship_menu_open_to_map = 2;
    skies_save_anywhere_poll(12);
    CHECK(save_requested == 0 && strstr(logged, "opening the save menu on route 99") != NULL);

    if (failures == 0) {
        printf("save anywhere: the buttons and the second screen's Save ask as they should\n");
    }
    return failures != 0;
}
