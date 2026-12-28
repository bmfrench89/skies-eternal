/*
 * Load where saved (--load-where-saved, docs/saves.md, decision 0033): a loaded save puts
 * the player back on the spot he saved on, facing the way he faced, with the camera and the
 * scene's colour as they were, instead of where the scene's script puts him after a load
 * (most often its save point). Off by default, so the game loads as retail.
 *
 * How retail places him. A load sets the script variable 15 to 20000
 * (save_restore_game_from_image), a return from a battle to 10000 (battle_mode_state_machine,
 * stage_handler_find). Each scene's start script branches on it: on 10000 it puts the player
 * on the pose the battle left (apply_route_snapshot, script command 0x9C -> saved_pose_apply)
 * and lets the camera carry on; on 20000 it publishes a placement of its own
 * (route_command_kind1/_kind2 -> route_command_publish_kind1/2: the ground, the position and
 * the heading of its save point), asks for a camera aimed at that spot and sets the scene's
 * colour for the story's state. The player task applies the placement
 * (player_apply_route_command).
 *
 * What this changes. The load's branch runs as retail (the objects, flags and music it sets
 * up are the load's); three things it sets for its save point are swapped for the saved ones:
 *
 * - The placement: the first one the scene publishes while variable 15 is 20000, on the route
 *   and letter the save names, becomes the saved pose (image +0x16E8, what retail restores
 *   into field_persistent_state +0x38..+0x4C) on the ground he stood on. The ground (the mesh selector
 *   the player's ground probe state keeps at +0x2A) is what picks the light area and so the
 *   objects drawn (light_area_step); a placement without it keeps the old one's. The port
 *   writes it into the image at +0x1700, a halfword retail reads into saved_pose_floors but never
 *   writes, marked by "LW" at +0x1702. Either way it is checked against the meshes loaded
 *   under the spot (resolve_ground): with no floor there (a room loaded on demand), the
 *   scene's own placement stands.
 * - The camera: the first request the camera takes after the placement becomes the one it
 *   last took before the save. A field's camera is set by script entries that trigger lines
 *   along the way run (Alfonso's ship's balcony camera is entry M06100, on the ladder down to
 *   it), not by where the player stands, so it is recorded.
 * - The scene's colour (the fade layer's mode, colour and ranges, fade_layer_request): set by the
 *   same kind of entries (the ship's red alert inside, a pale blue out on the balcony); each
 *   time the scene sets it before the player has control, it is put back as saved.
 *
 * The camera and colour go into image bytes retail never writes or reads (+0x1720..+0x236F
 * are zero in every save seen, the port's and Dolphin's): see IMAGE_BLOCK. A save from retail
 * or without the option has none, and keeps the scene's camera and colour.
 *
 * SKIES_LOAD_TRACE=1 logs the player's ground, light area, fade layer, pose and the live
 * camera each frame for 600 frames after a load; SKIES_LOAD_TRACE=all logs each change of
 * them for the whole run.
 */

#include "platform.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::save"

#define LOADED_FROM_SAVE 20000
#define WORLD_MAP_ROUTE 99
#define GROUND_UNKNOWN 0xFFFFu
#define UNSET 3.4028235e38f /* a script value given as "none" */

#define IMAGE_ROUTE 0x16B0u
#define IMAGE_LETTER 0x16B4u
#define IMAGE_POSE 0x16E8u   /* three floats, three words: field_persistent_state +0x38 */
#define IMAGE_GROUND 0x1700u /* halfword: saved_pose_floors[0] */
#define IMAGE_MARK 0x1702u   /* "LW": the port wrote +0x1700 */

/* The block, in host byte order (every port target is little-endian), 0xADC bytes of the
 * 0xC50 free: "LWB2", the camera request (0x70 bytes, camera_request's retail layout), the
 * live-camera snapshot a kind-0 request reads (field_script_state +0x18FC, 0x18 bytes), the fade
 * layer asked for (fade_layer_request +0x00..+0x27), the scene's twelve light records
 * (scene_lights, 0x1E0 bytes), the scripted light tracks (field_script_state +0xC68..+0x14AB:
 * seven tracks' active words, key counts, timers and keys; tracks 0 to 2, the point,
 * ambient and directional lights the scene scripts set, are the ones put back) and the
 * ship map shown (ship_map_shown). */
#define IMAGE_BLOCK 0x1720u
#define BLOCK_TAG "LWB2"
#define CAMERA_REQUEST_SIZE 0x70u
#define CAMERA_SNAPSHOT 0x18FCu
#define CAMERA_SNAPSHOT_SIZE 0x18u
#define FADE_SIZE 0x28u
#define LIGHTS_SIZE 0x1E0u
#define TRACKS 0xC68u
#define TRACKS_SIZE 0x844u
#define SCENE_TRACKS 3
#define BLOCK_REQUEST (IMAGE_BLOCK + 4)
#define BLOCK_SNAPSHOT (BLOCK_REQUEST + CAMERA_REQUEST_SIZE)
#define BLOCK_FADE (BLOCK_SNAPSHOT + CAMERA_SNAPSHOT_SIZE)
#define BLOCK_LIGHTS (BLOCK_FADE + FADE_SIZE)
#define BLOCK_TRACKS (BLOCK_LIGHTS + LIGHTS_SIZE)
#define BLOCK_MAP (BLOCK_TRACKS + TRACKS_SIZE)
#define BLOCK_END (BLOCK_MAP + 4)
_Static_assert(BLOCK_END <= 0x2360u, "the block must end before the dialogue log's tag at +0x2360 (dialogue_log.cpp)");

extern uint8_t *player_actor;  /* the player actor (host pointer to its retail-layout payload) */
extern uint8_t party_route[]; /* +0x04 the route, +0x08 its letter */
extern uint8_t field_script_state[]; /* the script runtime (retail layout); +0x1580 variable 15 */
extern uint8_t live_camera[]; /* the live camera (retail layout); +0x10 its position */
extern uint8_t camera_request[]; /* the camera request record (retail layout) */
extern uint8_t field_camera_state[]; /* the field camera's state (camera_state.h): +0x00 kind, +0x70 pitch,
                                  yaw, roll, +0xD0 the follow distance limit */
extern uint8_t fade_layer_tweens[]; /* the fade layer's tweens: colour steps +0x24, range steps +0x48 */
extern uint8_t fade_layer_request[]; /* the fade layer asked for: +0x01 mode, +0x10 colour, +0x18..+0x24 ranges, +0x28 area */
extern uint8_t fade_layer_current[]; /* the fade layer in force: +0x28 its light area */
extern uint8_t scene_lights[]; /* the scene's twelve light records (scene_light.c) */
extern uint16_t ship_map_shown;  /* the ship map shown (map_display_switch_ship) */
extern void *field_record_spawned_object(uint32_t id);
extern void map_display_switch_ship(uint32_t id);
extern int32_t screen_fading;   /* 1 while a fade runs */
extern int32_t player_control_locked;   /* 1 while the player has no free control */

enum { IDLE, ARMED, PLACED };

static int enabled;

#include "../savestate/kept_begin.h" /* save states keep a load of the game's under way */
static int state = IDLE;
static int route;
static uint8_t letter;
static int entered_as; /* variable 15 while the scene sets up: a load's, or skies_load_where_saved_again's */
static float position[3];
static int32_t rotation[3];
static uint16_t ground;
static int faded;          /* the scene's fade-in has started */
static int held;           /* a placement published before the fade-in still waits for the player */
static uint16_t placed_ground;
static int checked;          /* the ground under the saved spot was found in the loaded floors */
static float scene_values[6]; /* the scene's last placement, put back when the spot has no floor */
static int32_t scene_ground;
static int have_block;     /* the save holds the camera and colour */
static int camera_pending; /* the scene's camera is still to be replaced */
static uint8_t saved_request[CAMERA_REQUEST_SIZE];
static uint8_t saved_snapshot[CAMERA_SNAPSHOT_SIZE];
static uint8_t saved_fade[FADE_SIZE];
static uint8_t saved_lights[LIGHTS_SIZE];
static uint8_t saved_tracks[TRACKS_SIZE];
static uint16_t saved_map;

/* The camera request the camera last took, and the snapshot a kind-0 request reads, as they
 * were then: what a save records. */
static uint8_t last_request[CAMERA_REQUEST_SIZE];
static uint8_t last_snapshot[CAMERA_SNAPSHOT_SIZE];
static int have_last_request;
#include "../savestate/kept_end.h"

static unsigned int trace_frames;
static int trace_all = -1;

void skies_load_where_saved_enable(int on) { enabled = on; }

int skies_load_where_saved_enabled(void) { return enabled; }

static int32_t variable15(void) {
    int32_t value;
    memcpy(&value, field_script_state + 0x1580, sizeof(value));
    return value;
}

static int32_t current_route(void) {
    int32_t value;
    memcpy(&value, party_route + 4, sizeof(value));
    return value;
}

static uint8_t *player_ground_record(void) {
    uint32_t guest;
    if (player_actor == NULL) {
        return NULL;
    }
    memcpy(&guest, player_actor + 0x1B8, sizeof(guest));
    return guest != 0 ? (uint8_t *)skies_host_address(guest) : NULL;
}

/*
 * The follow camera (kind 1) turns behind the player as he walks (camera_follow_step), so
 * the request that set it up says nowhere where it looks now. When the camera is following,
 * the saved request asks for the angles it has now: option 0x20 aims along the rotation at
 * +0x34 (camera_apply_view_request copies it to the state's +0x70; camera_follow_setup reads
 * the yaw from there), 0x400 gives the pitch at +0x5A and 0x800 the distance limit at +0x5C,
 * which camera_follow_setup puts the eye at. Options 8 and 0x10 (aim from a point) would win
 * over 0x20 and are cleared.
 */
static void follow_as_seen(uint8_t *request) {
    int16_t camera_kind;
    int16_t options;
    int32_t angles[3];
    uint16_t pitch;
    float limit;

    memcpy(&camera_kind, field_camera_state, 2);
    if (request[0] == 3 && camera_kind == 3) {
        /* Kind 3 keeps its eye and look-at point at fixed offsets from a base (+0xAC) that
         * trails the player by up to its limits (camera_follower_ease_toward), and its setup
         * puts the base on the player: ask for the base (option 2, the anchor at +0x04, which
         * camera_kind3_setup copies to it) and the eye's offset (0x10, +0x28) as they are. */
        memcpy(&options, request + 2, 2);
        options = (int16_t)(options | 2 | 0x10);
        memcpy(request + 2, &options, 2);
        memcpy(request + 0x04, field_camera_state + 0xAC, 12);
        memcpy(request + 0x28, field_camera_state + 0x58, 12);
        return;
    }
    if (request[0] != 1 || camera_kind != 1) {
        return;
    }
    memcpy(angles, field_camera_state + 0x70, sizeof(angles));
    memcpy(&limit, field_camera_state + 0xD0, sizeof(limit));
    memcpy(&options, request + 2, 2);
    options = (int16_t)((options & ~0x18) | 0x20 | 0x400 | 0x800);
    memcpy(request + 2, &options, 2);
    memcpy(request + 0x34, angles, sizeof(angles));
    pitch = (uint16_t)angles[0];
    memcpy(request + 0x5A, &pitch, 2);
    memcpy(request + 0x5C, &limit, sizeof(limit));
}

/*
 * Called by save_build_image_from_game, which builds the image the save menu writes. Off the
 * world map, writes the ground the player stands on at +0x1700 and the camera and colour
 * block (IMAGE_BLOCK).
 */
void skies_load_where_saved_stamp(uint8_t *image) {
    uint8_t *record;

    if (!enabled || current_route() == WORLD_MAP_ROUTE) {
        return;
    }
    record = player_ground_record();
    if (record != NULL) {
        memcpy(image + IMAGE_GROUND, record + 0x2A, 2);
        image[IMAGE_MARK] = 'L';
        image[IMAGE_MARK + 1] = 'W';
    }
    if (have_last_request) {
        memcpy(image + IMAGE_BLOCK, BLOCK_TAG, 4);
        memcpy(image + BLOCK_REQUEST, last_request, CAMERA_REQUEST_SIZE);
        follow_as_seen(image + BLOCK_REQUEST);
        memcpy(image + BLOCK_SNAPSHOT, last_snapshot, CAMERA_SNAPSHOT_SIZE);
        memcpy(image + BLOCK_FADE, fade_layer_request, FADE_SIZE);
        memcpy(image + BLOCK_LIGHTS, scene_lights, LIGHTS_SIZE);
        memcpy(image + BLOCK_TRACKS, field_script_state + TRACKS, TRACKS_SIZE);
        memcpy(image + BLOCK_MAP, &ship_map_shown, 2);
    }
}

/* Called by save_restore_game_from_image once it has restored the image. */
void skies_load_where_saved_arm(const uint8_t *image) {
    if (!enabled) {
        return;
    }
    memcpy(&route, image + IMAGE_ROUTE, sizeof(route));
    letter = image[IMAGE_LETTER];
    memcpy(position, image + IMAGE_POSE, sizeof(position));
    memcpy(rotation, image + IMAGE_POSE + 12, sizeof(rotation));
    if (image[IMAGE_MARK] == 'L' && image[IMAGE_MARK + 1] == 'W') {
        memcpy(&ground, image + IMAGE_GROUND, sizeof(ground));
    } else {
        ground = GROUND_UNKNOWN;
    }
    have_block = memcmp(image + IMAGE_BLOCK, BLOCK_TAG, 4) == 0;
    if (have_block) {
        memcpy(saved_request, image + BLOCK_REQUEST, CAMERA_REQUEST_SIZE);
        memcpy(saved_snapshot, image + BLOCK_SNAPSHOT, CAMERA_SNAPSHOT_SIZE);
        memcpy(saved_fade, image + BLOCK_FADE, FADE_SIZE);
        memcpy(saved_lights, image + BLOCK_LIGHTS, LIGHTS_SIZE);
        memcpy(saved_tracks, image + BLOCK_TRACKS, TRACKS_SIZE);
        memcpy(&saved_map, image + BLOCK_MAP, 2);
    }
    entered_as = LOADED_FROM_SAVE;
    faded = 0;
    held = 0;
    checked = 0;
    camera_pending = 0;
    if (getenv("SKIES_LOAD_TRACE") != NULL) {
        trace_frames = 600;
    }
    if (route == WORLD_MAP_ROUTE) {
        state = IDLE;
        return;
    }
    state = ARMED;
    skies_log(SKIES_LOG_INFO, MODULE, "load where saved: route %d%c at (%.1f, %.1f, %.1f), ground %s, %s", route,
              letter ? letter : ' ', position[0], position[1], position[2],
              ground == GROUND_UNKNOWN ? "not saved" : "saved",
              have_block ? "camera and colour saved" : "no camera or colour saved");
}

/* Called when the loaded scene placed nobody and is entered again as if from scene `from`
 * (unplaced_load.c): what was read from the save still waits for a placement. */
int skies_load_where_saved_again(int from) {
    if (!enabled || route != current_route()) {
        return 0;
    }
    entered_as = from;
    faded = held = checked = camera_pending = 0;
    state = ARMED;
    return 1;
}

/* The collision pool table (ground_floor_position's; retail layout, as src/devtools/navigate.c
 * reads it) and the floor query itself. */
typedef struct {
    uint32_t allocation_00; /* guest address of its 0x90-byte meshes; selector at mesh +0x8E */
    uint8_t pad_04[4];
    uint16_t selector_08;
    int16_t mesh_count_0A;
    uint32_t field_0C;
} GroundPool;
extern int16_t collision_pools_registered;
extern GroundPool *collision_pool_table;
extern int ground_floor_position(float *position, void *state);

#define FLOOR_SEARCH_ABOVE 8.0f /* searched down from this far above the saved height */
#define FLOOR_TOLERANCE 4.0f    /* a floor this close to the saved height is his */

/*
 * The mesh under the saved spot: each loaded pool's each mesh alone (flag 2, no neighbours) is
 * asked for its floor from just above the saved height; the saved mesh wins when it has a
 * floor there, else the one nearest the saved height. Returns 0 when no loaded mesh has a
 * floor near the spot (a room the scene loads on demand, not loaded now).
 */
static int ground_at(const float spot[3], uint16_t *out_mesh) {
    int pool;
    int mesh;
    int active = collision_pools_registered;
    float best = FLOOR_TOLERANCE;
    int found = 0;

    for (pool = 0; pool < 8 && active > 0; pool++) {
        const GroundPool *entry = &collision_pool_table[pool];
        const uint8_t *meshes;
        if (entry->allocation_00 == 0) {
            continue;
        }
        active--;
        meshes = skies_host_address(entry->allocation_00);
        for (mesh = 0; mesh < entry->mesh_count_0A; mesh++) {
            uint8_t probe[0x34];
            float point[3];
            uint16_t selector;
            int16_t pool_index = (int16_t)pool;
            int16_t mesh_index = (int16_t)mesh;
            uint16_t flags = 2;
            float distance;

            memcpy(&selector, meshes + 0x90 * mesh + 0x8E, sizeof(selector));
            memset(probe, 0, sizeof(probe));
            memcpy(probe + 0x28, &entry->selector_08, 2);
            memcpy(probe + 0x2A, &selector, 2);
            memcpy(probe + 0x2C, &pool_index, 2);
            memcpy(probe + 0x2E, &mesh_index, 2);
            memcpy(probe + 0x30, &flags, 2);
            point[0] = spot[0];
            point[1] = spot[1] + FLOOR_SEARCH_ABOVE;
            point[2] = spot[2];
            if (!ground_floor_position(point, probe)) {
                continue;
            }
            distance = point[1] > spot[1] ? point[1] - spot[1] : spot[1] - point[1];
            if (distance <= FLOOR_TOLERANCE && selector == ground) {
                *out_mesh = selector;
                return 1;
            }
            if (distance < best || (!found && distance <= best)) {
                best = distance;
                *out_mesh = selector;
                found = 1;
            }
        }
    }
    return found;
}

static int resolve_ground(uint16_t *out_mesh) { return ground_at(position, out_mesh); }

/* Puts the saved colour back on the fade layer asked for (mode, colour, ranges), its tweens
 * stopped; the light area step carries it to the layer in force. */
static void restore_fade(void) {
    int32_t none = 0;

    fade_layer_request[0x01] = saved_fade[0x01];
    memcpy(fade_layer_request + 0x10, saved_fade + 0x10, 4);
    memcpy(fade_layer_request + 0x18, saved_fade + 0x18, 0x10);
    memcpy(fade_layer_tweens + 0x24, &none, sizeof(none));
    memcpy(fade_layer_tweens + 0x48, &none, sizeof(none));
}

/* Puts the scene's lights back as saved: the twelve records (scene_light_give_all gives them
 * to the renderer each frame) and the scripted tracks of the point, ambient and directional
 * lights (script_light_tracks_step steps them), so a pulse the scene starts stops and one
 * that ran when the save was made runs on. The numbered lights' tracks (3 to 6) belong to
 * the scene's objects and are left to it. */
static void restore_lights(void) {
    static const struct {
        uint32_t offset;
        uint32_t size;
    } fields[] = {
        {0xC68, 4},     /* active */
        {0xC84, 2},     /* key count */
        {0xC94, 4},     /* time left */
        {0xCB0, 4},     /* length */
        {0xCCC, 0x120}, /* eight keys of 0x24 bytes */
    };
    unsigned int field;

    memcpy(scene_lights, saved_lights, LIGHTS_SIZE);
    for (field = 0; field < sizeof(fields) / sizeof(fields[0]); field++) {
        uint32_t at = fields[field].offset;
        memcpy(field_script_state + at, saved_tracks + (at - TRACKS), fields[field].size * SCENE_TRACKS);
    }
}

/* Shows the ship map the save showed, when the scene has it (select_ship_map picks one by
 * the object that carries it; the ship's rooms and decks each have their own). */
static void restore_map(void) {
    if (saved_map != 0 && saved_map != ship_map_shown && field_record_spawned_object(saved_map) != NULL) {
        map_display_switch_ship(saved_map);
    }
}

/* Puts back everything the scene's load set for its save point and the save recorded. */
static void restore_scene(void) {
    restore_fade();
    restore_lights();
}

/* Asks light_area_step to switch to the player's light area again, which re-marks the
 * objects it lights and draws (light_area_switch_record), as walking into it does. */
static void relight(void) {
    fade_layer_current[0x28] = 0xFF;
    fade_layer_current[0x29] = 0xFF;
}

extern void ground_probe_state_init(int pool_selector, int mesh_selector, void *record);
extern uint8_t placement_command_block[]; /* the placement command block: kind, ground, six values */

/* Once the saved spot is known to have a floor, the scene's camera, colour and lights give
 * way to the saved ones until the fade-in. */
static void spot_confirmed(uint16_t ground_found) {
    checked = 1;
    placed_ground = ground_found;
    camera_pending = have_block;
    if (have_block) {
        restore_scene();
    }
    skies_log(SKIES_LOG_INFO, MODULE,
              "load where saved: placed on the saved spot (ground %d) instead of the scene's", ground_found);
}

/* Re-seats the player's ground probe on a ground, as player_apply_route_command does. */
static void reseat(uint16_t ground_found) {
    uint8_t *record = player_ground_record();
    uint16_t kept;

    if (record != NULL) {
        memcpy(&kept, record + 0x30, sizeof(kept));
        ground_probe_state_init(0xFFFF, ground_found, record);
        memcpy(record + 0x30, &kept, sizeof(kept));
    }
}

/* Publishes the scene's own placement again, for the player task to apply. */
static void place_as_scene(void) {
    int32_t kind = 1;

    memcpy(placement_command_block + 0x04, &scene_ground, sizeof(scene_ground));
    memcpy(placement_command_block + 0x08, scene_values, sizeof(scene_values));
    memcpy(placement_command_block, &kind, sizeof(kind));
}

/* For a loaded scene that places nobody (unplaced_load.c): publishes a placement on the floor at
 * `spot`; 0 when no loaded floor is there. */
int skies_load_place_at(const float spot[3], int32_t heading) {
    float values[6] = {spot[0], spot[1], spot[2], UNSET, (float)heading / 182.04445f, UNSET};
    int32_t kind = 1, ground_found_word;
    uint16_t ground_found;

    if (!ground_at(spot, &ground_found)) {
        return 0;
    }
    ground_found_word = ground_found;
    memcpy(placement_command_block + 0x04, &ground_found_word, sizeof(ground_found_word));
    memcpy(placement_command_block + 0x08, values, sizeof(values));
    memcpy(placement_command_block, &kind, sizeof(kind));
    relight();
    return 1;
}

/* Whether the player stands on some ground: his probe names a mesh. */
int skies_load_player_grounded(void) {
    uint8_t *record = player_ground_record();
    uint16_t mesh = GROUND_UNKNOWN;

    if (record != NULL) {
        memcpy(&mesh, record + 0x2A, sizeof(mesh));
    }
    return mesh != GROUND_UNKNOWN;
}

static int loading_scene(void) {
    return variable15() == entered_as && current_route() == route && party_route[8] == letter && !faded;
}

/* A published placement the player task has not applied yet: it applies none while a script
 * holds the player. */
static int placement_waiting(void) {
    int32_t kind;
    memcpy(&kind, placement_command_block, sizeof(kind));
    return kind != 0;
}

/*
 * Called by player_apply_route_command before it applies a published placement (the scene's
 * values and ground). Each placement the loaded scene publishes before its fade-in (a scene
 * may place him twice: a default, then its load branch's) becomes the saved pose; returns 1
 * with it and the ground, and the caller puts them in place of the script's. The ground is
 * the floor found under the saved pose. A floor the scene loads later (the scene's own
 * placement names a ground no loaded floor has yet) is waited for: he stands on the scene's
 * ground meanwhile, and the poll checks each frame until the fade-in.
 *
 * Sailors' Island (route 4a) publishes its load spot, inside the inn, while its script holds
 * the player, so the player task applies it only when he is let go, after the fade-in: one
 * that was already waiting as the fade-in started (`held`) is swapped as well.
 */
int skies_load_where_saved_take(const float values[6], int32_t ground_published, float out_position[3],
                                int32_t out_rotation[3], uint16_t *out_ground) {
    if (state == PLACED && checked && held && current_route() == route) {
        held = 0;
        skies_log(SKIES_LOG_INFO, MODULE,
                  "load where saved: the scene's placement held since before its fade-in left out as well");
        *out_ground = placed_ground;
        memcpy(out_position, position, sizeof(position));
        memcpy(out_rotation, rotation, sizeof(rotation));
        return 1;
    }
    if (state == IDLE || !loading_scene()) {
        return 0;
    }
    if (position[0] == 0.0f && position[1] == 0.0f && position[2] == 0.0f) {
        state = IDLE; /* the save holds no field pose: the player was a ship (route 122a) */
        skies_log(SKIES_LOG_INFO, MODULE, "load where saved: the save holds no field pose; kept the scene's spot");
        return 0;
    }
    memcpy(scene_values, values, sizeof(scene_values));
    scene_ground = ground_published;
    if (state == PLACED && checked) {
        *out_ground = placed_ground;
    } else if (resolve_ground(out_ground)) {
        spot_confirmed(*out_ground);
    } else if (ground_published != 0x7FFFFFFF) {
        *out_ground = (uint16_t)ground_published;
        checked = 0;
    } else {
        return 0;
    }
    memcpy(out_position, position, sizeof(position));
    memcpy(out_rotation, rotation, sizeof(rotation));
    state = PLACED;
    return 1;
}

/*
 * Called by camera_apply_view_request with the request it is about to take. Between the
 * placement and the fade-in each request is the scene's camera for its save point: the saved
 * request takes its place (with the snapshot a kind-0 request reads). Then remembers the
 * request the camera takes, for the next save.
 */
void skies_load_where_saved_camera_request(uint8_t *request) {
    if (!enabled) {
        return;
    }
    if (state == PLACED && checked && have_block && !faded) {
        memcpy(request, saved_request, CAMERA_REQUEST_SIZE);
        memcpy(field_script_state + CAMERA_SNAPSHOT, saved_snapshot, CAMERA_SNAPSHOT_SIZE);
        if (camera_pending) {
            skies_log(SKIES_LOG_INFO, MODULE, "load where saved: the camera as saved (kind %d) instead of the scene's",
                      (int8_t)request[0]);
        }
        camera_pending = 0;
    }
    memcpy(last_request, request, CAMERA_REQUEST_SIZE);
    memcpy(last_snapshot, field_script_state + CAMERA_SNAPSHOT, CAMERA_SNAPSHOT_SIZE);
    have_last_request = 1;
}

#define WALK_IN_REACH 48.0f /* the longest walk-in a scene scripts is 40 units */
#define GROUND 1.1754944e-38f /* a script height given as "the floor's" */

static int near_spot(const float goal[3], const float spot[3]) {
    float x = goal[0] == UNSET ? 0.0f : goal[0] - spot[0];
    float z = goal[2] == UNSET ? 0.0f : goal[2] - spot[2];
    if (goal[1] != UNSET && goal[1] != GROUND && spot[1] != UNSET && spot[1] != GROUND) {
        float y = goal[1] - spot[1]; /* a lift or a drop ends elsewhere, though straight below */
        if (y > WALK_IN_REACH || y < -WALK_IN_REACH) {
            return 0;
        }
    }
    return x * x + z * z <= WALK_IN_REACH * WALK_IN_REACH;
}

/*
 * Called by script_actor_step before it runs a message a script command posted to the player.
 * Scenes with no load branch of their own (Nasrad's market, route 13c, and some forty others)
 * run on a load the branch of whoever comes through the door: place him in the doorway, fade
 * in, walk him a few steps into the room (route_path_tag6, parse_route_object, load_route_path)
 * or set his pose there again (post_object_tag04). He is on the saved spot by then, so the walk
 * turned him, and took him back to the door from anywhere else in the room. Until he has
 * control, such a move that ends within WALK_IN_REACH of the scene's own placement, or of the
 * saved spot (some walk him on from where he stands), is dropped: returns 1 and the caller
 * takes the message as done. Moves that end elsewhere are a scene's own staging and run.
 */
int skies_load_where_saved_skip_move(const void *actor, int kind, const uint8_t *message) {
    float goal[3];

    if (state != PLACED || !checked || actor != player_actor) {
        return 0;
    }
    if (kind == 4) { /* a pose: position at +0x1C */
        memcpy(goal, message + 0x1C, sizeof(goal));
    } else if (kind == 6 || kind == 7 || kind == 0x21) { /* a path: count +0x1C, 0x30-byte points +0x20 (host pointer) */
        const uint8_t *points;
        uint32_t count;
        memcpy(&count, message + 0x1C, sizeof(count));
        memcpy(&points, message + 0x20, sizeof(points));
        if (count == 0 || points == NULL) {
            return 0;
        }
        memcpy(goal, points + (count - 1) * 0x30, sizeof(goal));
    } else {
        return 0;
    }
    if (!near_spot(goal, scene_values) && !near_spot(goal, position)) {
        return 0;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "load where saved: left out the scene's walk-in to (%.1f, %.1f, %.1f) (message %d)",
              goal[0], goal[1], goal[2], kind);
    return 1;
}

/* Called by fade_layer_set_mode, the last step of the scene's colour commands: while the
 * loaded scene sets up, its colour is put back as saved. */
void skies_load_where_saved_fade_set(void) {
    if (enabled && state == PLACED && checked && have_block) {
        restore_fade();
    }
}

static void trace(unsigned int frame) {
    static char last[256];
    char line[256];
    float pose[3];
    float camera[3];
    int32_t heading;
    uint16_t pool = 0;
    uint16_t selector = 0;
    uint16_t light_target;
    uint16_t light_current;
    uint32_t colour;
    uint32_t colour_in_force;
    uint8_t *record = player_ground_record();

    memcpy(pose, player_actor + 0x38, sizeof(pose));
    memcpy(&heading, player_actor + 0x48, sizeof(heading));
    memcpy(camera, live_camera + 0x10, sizeof(camera));
    memcpy(&light_target, fade_layer_request + 0x28, sizeof(light_target));
    memcpy(&light_current, fade_layer_current + 0x28, sizeof(light_current));
    memcpy(&colour, fade_layer_request + 0x10, sizeof(colour));
    memcpy(&colour_in_force, fade_layer_current + 0x10, sizeof(colour_in_force));
    if (record != NULL) {
        memcpy(&pool, record + 0x28, sizeof(pool));
        memcpy(&selector, record + 0x2A, sizeof(selector));
    }
    snprintf(line, sizeof(line),
             "v15 %d ground %04X/%04X light %04X/%04X colour %d %08X/%08X tracks %d%d%d map %d fade %d busy %d",
             variable15(), pool, selector, light_target, light_current, fade_layer_request[1], colour, colour_in_force,
             field_script_state[0xC68] != 0, field_script_state[0xC6C] != 0, field_script_state[0xC70] != 0, ship_map_shown, screen_fading,
             player_control_locked);
    if (trace_frames > 0 || strcmp(line, last) != 0) {
        skies_log(SKIES_LOG_INFO, MODULE, "load trace %u: %s pos (%.1f %.1f %.1f) h %d cam (%.1f %.1f %.1f)", frame,
                  line, pose[0], pose[1], pose[2], heading & 0xFFFF, camera[0], camera[1], camera[2]);
        memcpy(last, line, sizeof(last));
    }
    if (trace_frames > 0) {
        trace_frames--;
    }
}

/*
 * Once a frame (the VI boundary). Placed on a floor not loaded yet: checks for it each frame
 * and re-seats the ground probe on it once it loads; with none by the fade-in, publishes the
 * scene's placement again. Placed: keeps the saved colour and lights, and as the fade-in
 * starts re-marks the light area (objects the scene made after the placement were not
 * marked), shows the saved ship map and asks for the saved camera if the scene asked for
 * none; once the player has control after it, does the light area and the map once more and
 * is done. Armed with no placement by the fade-in: gives up.
 */
void skies_load_where_saved_poll(unsigned int frame) {
    uint16_t ground_found;
    int fade_starts;

    if (!enabled) {
        return;
    }
    if (state != IDLE && player_actor != NULL && current_route() != route) {
        state = IDLE; /* left the scene before its fade-in */
    }
    if (state == PLACED && !checked && player_actor != NULL && loading_scene() && resolve_ground(&ground_found)) {
        reseat(ground_found);
        skies_log(SKIES_LOG_INFO, MODULE, "load where saved: the saved spot's floor loaded after the placement");
        spot_confirmed(ground_found);
    }
    if (state == PLACED && checked && have_block) {
        restore_scene(); /* the scene sets its lights as it goes; until he has control, as saved */
    }
    fade_starts = state != IDLE && player_actor != NULL && current_route() == route && !faded && screen_fading == 1;
    if (fade_starts) {
        faded = 1; /* the scene's fade-in, not the load menu's fade-out */
        held = placement_waiting();
        if (state == ARMED) {
            skies_log(SKIES_LOG_INFO, MODULE, "load where saved: the scene placed no one before its fade-in; kept its spot");
            state = IDLE;
        } else if (!checked) {
            if (!held) { /* else the scene's own is still to come */
                place_as_scene();
            }
            skies_log(SKIES_LOG_INFO, MODULE,
                      "load where saved: no floor loaded under (%.1f, %.1f, %.1f); put back the scene's spot",
                      position[0], position[1], position[2]);
            state = IDLE;
        } else {
            relight();
            if (have_block) {
                restore_map();
            }
            if (camera_pending) {
                memcpy(camera_request, saved_request, CAMERA_REQUEST_SIZE);
                memcpy(field_script_state + CAMERA_SNAPSHOT, saved_snapshot, CAMERA_SNAPSHOT_SIZE);
                camera_pending = 0;
                skies_log(SKIES_LOG_INFO, MODULE,
                          "load where saved: the scene asked for no camera; asked for the saved one");
            }
        }
    }
    if (state == PLACED && faded && !(held && placement_waiting()) && player_actor != NULL && player_control_locked == 0 && screen_fading == 0) {
        relight();
        if (have_block) {
            restore_map();
        }
        state = IDLE;
    }
    if (trace_all < 0) {
        const char *mode = getenv("SKIES_LOAD_TRACE");
        trace_all = mode != NULL && strcmp(mode, "all") == 0;
    }
    if ((trace_frames > 0 || trace_all) && player_actor != NULL) {
        trace(frame);
    }
}
