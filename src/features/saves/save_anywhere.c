/*
 * Save anywhere (--save-anywhere, decision 0017, docs/saves.md): L + R + Z on
 * controller 1 opens the game's own save menu wherever the player has free control in
 * the field or on the world map, as a save point's script or the world map's menu
 * does. Off by default, so the game saves where retail does.
 *
 * The request is the one the game makes: a save point's script command (0x8A,
 * script_cmd_route_transition_wait -> route_transition_request -> ship_route_transition_request_stored) and the world map's ship menu
 * (worldmap_ship_menu_task -> ship_route_transition_request_fixed) set save_requested, and the scene's save task
 * ship_field_to_battle_transition_task (created at every scene load by field_mode_setup -> ship_route_transition_task_create) fades out,
 * opens the save menu card_menu_open_to_save with the location to record and fades back. Where the
 * request comes from decides that location, so on route 99 the port goes through the world
 * map's own menu (save_at_world_map = 1, location 0x3C), and elsewhere asks as a save point does
 * (save_at_world_map = 0, the scene's location byte script_byte_variables[0x2C]).
 *
 * It asks only when the game itself would open its field menu (field_menu_opener_task state 1)
 * and nothing else has the screen: the field mode (main_mode 6), the player task's
 * free-control flag clear (player_control_locked, obj_player_act_task and field_ship_route_update clear it each
 * frame the player can move), no menu block from the event flags (event_flag_bits +0x84
 * bit 31), no camera mode 0x0C (camera_kind_current), no fade (screen_fading), menus enabled
 * (field_menu_allowed), no encounter starting (encounter_gate), no task holding the scheduler
 * (task_index_limit, which the field menu, the ship menu and the save task limit), no
 * card operation or reset pending (card_write_in_progress, reset_in_progress), and the save task idle
 * in state 1 with no request. The poll runs at the VI frame boundary, after a frame's
 * tasks have run, and reads the buttons that frame saw.
 *
 * On the world map Z opens the Map / To Bridge / Save panel (the pad code gives every Z a
 * START, controller_read_pads), which holds the game before the poll runs. So there
 * field_ship_route_update reads the three buttons itself (skies_save_anywhere_combo) and
 * starts the panel's task with Save already chosen (worldmap_ship_menu_task). The save task
 * counts on that: on route 99 it leaves the scheduler's limit to the panel, and without it
 * the ship sails on under the save menu with its gauge and compass drawn over it.
 *
 * The second screen's Save button (--companion) asks the same ways: elsewhere as the poll does,
 * on the world map through the ship's next update (skies_save_anywhere_take_request), so the
 * panel holds the ship there too. Where the story keeps Save off that panel the button stays
 * dark (L + R + Z opens the panel as it is).
 */

#include "platform.h"

#include "auto_save.h"

#include <stdint.h>

#define MODULE "skies::save"

#define BUTTON_Z 0x0010u
#define BUTTON_R 0x0020u
#define BUTTON_L 0x0040u
#define COMBO (BUTTON_L | BUTTON_R | BUTTON_Z)

#define MODE_FIELD 6
#define WORLD_MAP_ROUTE 99
#define CAMERA_MODE_BLOCKING 0x0C
#define NO_SCHEDULER_LIMIT 0x7FFFFFFF
#define FIELD_RUNNING 8 /* main_mode_states[MODE_FIELD]: the scene runs; 9 to 11 take it to a battle */
#define PANEL_BRIDGE_ONLY 2 /* script_byte_variables[0x11]: the ship's panel offers To Bridge alone */

/* The game's pad records (host table of six pointers, config/retail_data.json): held
 * buttons at +0x00, pressed this frame at +0x08. */
typedef struct PadRecord {
    uint32_t held_00;
    uint32_t pad_04;
    uint32_t pressed_08;
} PadRecord;
extern PadRecord *pad_record_table[6];

/* The scene's save task (ship_route_transition_task_create; host layout {task, word}); state at +0x19. */
extern uint8_t *ship_transition_task;

extern int32_t main_mode; /* main mode: 6 field, 7 battle */
extern int main_mode_states[]; /* each main mode's own state */
extern int32_t save_requested; /* save requested */
extern int32_t save_at_world_map; /* 1: the world map's request (location 0x3C) */
extern int32_t player_control_locked; /* 1 while the player has no free control */
extern int32_t player_input_diverted; /* 1 while the world map's panel has the buttons */
extern int32_t ship_menu_open_to_map; /* how the panel was last opened: 2 for this option's */
extern int32_t field_menu_allowed; /* 1 while the field menu may open */
extern int32_t screen_fading; /* 1 while a fade runs */
extern int32_t encounter_gate; /* the random-encounter gate: 0 when none is starting */
extern int32_t task_index_limit; /* the scheduler's task index limit */
extern int32_t card_write_in_progress; /* a card write is in progress */
extern int32_t reset_in_progress; /* a reset is in progress */
extern uint8_t event_flag_bits[]; /* the event flag words */
extern uint8_t party_route[]; /* +0x04: the route */
extern int8_t script_byte_variables[]; /* +0x11: which entries the ship's panel has (ship_menu_reset_for_mode) */
extern int32_t camera_kind_current(void);


static int enabled;
static int combo_was_held;
static const char *last_refusal;
static int ship_save_wanted; /* the second screen's button on the world map, for the ship's next update */

void skies_save_anywhere_enable(int on) { enabled = on; }

/* Why a save cannot be asked for now, or NULL when it can. The automatic saves ask too (auto_save.c). */
const char *skies_save_anywhere_refusal(void) {
    if (main_mode != MODE_FIELD) {
        return "not in the field or on the world map";
    }
    if (ship_transition_task == NULL || ship_transition_task[0x19] != 1 || save_requested != 0) {
        return "the scene's save task is busy";
    }
    if (reset_in_progress != 0 || card_write_in_progress != 0) {
        return "a reset or a card operation is pending";
    }
    if (task_index_limit != NO_SCHEDULER_LIMIT) {
        return "a menu or event holds the game";
    }
    if (player_control_locked == 1 || encounter_gate != 0) {
        return "the player has no free control";
    }
    if (*(uint32_t *)(event_flag_bits + 0x84) & 0x80000000u) {
        return "the current event forbids menus";
    }
    if ((int8_t)camera_kind_current() == CAMERA_MODE_BLOCKING) {
        return "the camera mode forbids menus";
    }
    if (screen_fading == 1) {
        return "the screen is fading";
    }
    if (field_menu_allowed != 1) {
        return "menus are not enabled yet";
    }
    return NULL;
}

/* The same for the second screen's button, which a finger can press at any moment of a frame's
 * work: also not while the scene is on its way to a battle, nor where the panel has no Save. */
static const char *button_refusal(void) {
    const char *why = skies_save_anywhere_refusal();
    if (why == NULL && main_mode_states[MODE_FIELD] != FIELD_RUNNING) {
        why = "the scene is not running";
    }
    if (why == NULL && *(int32_t *)(party_route + 4) == WORLD_MAP_ROUTE &&
        script_byte_variables[0x11] == PANEL_BRIDGE_ONLY) {
        why = "the ship's panel has no Save now";
    }
    return why;
}

/* Whether a scene holds the player (the second screen's dimming, companion.c): control is
 * locked, an event or a menu holds the scheduler, or the event forbids menus. Read only. */
int skies_save_anywhere_scene(void) {
    return player_control_locked == 1 || task_index_limit != NO_SCHEDULER_LIMIT ||
           (*(uint32_t *)(event_flag_bits + 0x84) & 0x80000000u) != 0;
}

/* Whether the option is on and its three buttons are down in the pad record this frame reads. */
int skies_save_anywhere_combo(void) {
    return enabled && pad_record_table[0] != NULL && (pad_record_table[0]->held_00 & COMBO) == COMBO;
}

void skies_save_anywhere_poll(unsigned int frame) {
    int held;
    const char *why;

    if (ship_save_wanted) {
        /* The button was pressed as the last frame ended, and this one passed without the ship. */
        ship_save_wanted = 0;
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the Save button ignored: the ship has no free control", frame);
    }
    if (!enabled || pad_record_table[0] == NULL) {
        return;
    }
    held = skies_save_anywhere_combo();
    if (!held || combo_was_held) {
        combo_was_held = held;
        return;
    }
    combo_was_held = 1;
    if (main_mode == MODE_FIELD && *(int32_t *)(party_route + 4) == WORLD_MAP_ROUTE) {
        /* The ship's own update has already acted on the press, this frame. */
        why = player_input_diverted == 1 && ship_menu_open_to_map == 2 ? NULL : "the ship has no free control";
    } else {
        why = skies_save_anywhere_refusal();
    }
    if (why != NULL) {
        if (why != last_refusal) {
            skies_log(SKIES_LOG_INFO, MODULE, "frame %u: L+R+Z ignored: %s", frame, why);
        }
        last_refusal = why;
        return;
    }
    last_refusal = NULL;
    if (*(int32_t *)(party_route + 4) != WORLD_MAP_ROUTE) {
        save_at_world_map = 0;
        save_requested = 1;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: L+R+Z: opening the save menu on route %d", frame,
              *(int32_t *)(party_route + 4));
}

int skies_save_anywhere_enabled(void) { return enabled; }

/* Whether a save could be asked for now (the second screen's Save button). */
int skies_save_anywhere_ready(void) { return enabled && button_refusal() == NULL; }

/* Whether the second screen's Save button waits for the ship; asking takes it. */
int skies_save_anywhere_take_request(void) {
    const int wanted = ship_save_wanted;
    ship_save_wanted = 0;
    return wanted;
}

/* The second screen's Save button: as L+R+Z, at the VI frame boundary. Returns 1 if the
 * save menu was asked for. */
int skies_save_anywhere_request(unsigned int frame) {
    const char *why;
    if (!enabled) {
        return 0;
    }
    why = button_refusal();
    if (why != NULL) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the Save button ignored: %s", frame, why);
        return 0;
    }
    if (*(int32_t *)(party_route + 4) == WORLD_MAP_ROUTE) {
        ship_save_wanted = 1;
    } else {
        save_at_world_map = 0;
        save_requested = 1;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: the Save button: opening the save menu on route %d", frame,
              *(int32_t *)(party_route + 4));
    return 1;
}
