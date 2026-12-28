/*
 * The second screen's companion (fork feature: a dual-screen handheld such as the AYN Thor).
 *
 * --companion turns it on. Once a frame, on the game thread (skies_companion_frame, from the
 * retrace wait in src/host/vi.c), it copies what the bottom screen shows into a snapshot:
 * the game's mode, where the party is, its gold, each party member's name, level, HP and
 * MP, and in a battle the Spirit gauge and the enemies' HP and element ratings. Until a
 * touch button is pressed it only reads the game's state, so nothing the game does or when
 * it does it changes. On Android the activity's
 * CompanionPresentation (platforms/android) shows it on the presentation display and
 * reads it through nativeReadCompanion; a seqlock (seq odd while the game thread writes)
 * lets it take a whole copy without a lock. Elsewhere it does nothing.
 *
 * The snapshot's layout is SkiesCompanionSnapshot below; the Java side reads the same
 * offsets (CompanionPresentation.java), so a change to one is a change to both and to
 * SKIES_COMPANION_VERSION.
 *
 * Beside it: the enemies' names as the game's own pictures (the US game has no enemy names
 * as text; nativeReadCompanionPictures), on foot the field's own map as far as the player has
 * explored it (nativeReadCompanionFieldMap), and the bottom screen's touch buttons, whose
 * commands (nativeCompanionCommand) wait in a small queue until the game thread applies
 * them here, at the frame boundary where the pad's combos act: fast-forward on or off,
 * the save menu (as --save-anywhere's L+R+Z, under its checks), random battles on or off.
 */

#include "platform.h"

#include "../../game/include/battle_access.h"
#include "../../game/include/battle_data.h"
#include "../../game/include/crew_entry.h"
#include "../../game/include/field_actor.h"
#include "../../game/include/game_progress.h"
#include "../../game/include/guest.h"
#include "../../game/include/main_mode.h"
#include "../../game/include/render_texture.h"
#include "../language/disc_source.h"
#include "../scripting/mod_places.h"

#include <SDL3/SDL_thread.h>

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __ANDROID__
#include <SDL3/SDL_system.h>
#include <jni.h>
#endif

#define MODULE "skies::companion"

#define SKIES_COMPANION_MAGIC 0x53434B53u /* "SKCS" */
#define SKIES_COMPANION_VERSION 8

/* What the bottom screen shows (kind). */
enum {
    COMPANION_NONE = 0,    /* boot, a reset */
    COMPANION_TITLE = 1,
    COMPANION_FIELD = 2,   /* on foot: a town, a dungeon */
    COMPANION_SKY = 3,     /* an open sky map: the world map and the like */
    COMPANION_BATTLE = 4,
    COMPANION_SHIP_BATTLE = 5,
    COMPANION_ENDING = 6
};

typedef struct CompanionMember {
    char name[12];     /* 0: NUL-ended, empty for an empty slot */
    int16_t hp;        /* 12 */
    int16_t hp_max;    /* 14 */
    int16_t mp;        /* 16 */
    int16_t mp_max;    /* 18 */
    int16_t level;     /* 20 */
    int16_t character; /* 22: the playable character (0 Vyse ... 5 Gilder), or -1 */
    uint32_t status;   /* 24: in a battle, the member's status flags (battle_slot_flags) */
} CompanionMember;     /* 28 */

typedef struct CompanionEnemy {
    char name[12];       /* 0: a stand-in ("enemy 5"); the US game's names are pictures */
    int8_t elements[6];  /* 12: the element ratings, green red purple blue yellow silver: damage of
                          * that element is multiplied by rating / 10 (battle_roll_scaled_amount) */
    int8_t pad[2];       /* 18 */
    int32_t picture;     /* 20: 1 when the name picture for this slot is in the pictures */
    int32_t hp;      /* 24 */
    int32_t hp_max;  /* 28 */
    uint32_t status; /* 32 */
    int32_t present; /* 36: standing (battle_slot_present) */
} CompanionEnemy;    /* 40 */

typedef struct CompanionNote {
    int32_t mark;  /* 0: NOTE_* */
    char text[28]; /* 4 */
} CompanionNote;   /* 32 */

typedef struct SkiesCompanionSnapshot {
    uint32_t magic;      /* 0 */
    uint32_t version;    /* 4 */
    uint32_t seq;        /* 8: odd while the game thread writes */
    uint32_t frame;      /* 12: frames since the game started */
    int32_t main_mode;   /* 16 */
    int32_t kind;        /* 20: COMPANION_* */
    int32_t route;       /* 24: the route (area) number */
    int32_t letter;      /* 28: its letter ('a'...), or 0 */
    int32_t gold;        /* 32 */
    int32_t spirit;      /* 36: in a battle */
    int32_t spirit_max;  /* 40 */
    int32_t enemy_count; /* 44: enemies present */
    char place[28];      /* 48: the place's name, or empty */
    uint32_t pictures;   /* 76: changes when a name picture changes (skies_companion_pictures) */
    CompanionMember party[4];  /* 80 */
    CompanionEnemy enemies[8]; /* 192 */
    uint32_t deck;       /* 512: the touch buttons' state, DECK_* */
    uint32_t fast_speed; /* 516: the fast-forward button's speed */
    int32_t ship_hp;     /* 520: in a ship battle, the party's ship as the game's screen shows it */
    int32_t ship_hp_max; /* 524 */
    int32_t enemy_ship_hp;     /* 528: and the enemy's */
    int32_t enemy_ship_hp_max; /* 532 */
    int32_t map;       /* 536: in the skies with the regions read, the world map's plane (0-2,
                        * script_byte_variables[0x30]); else -1 */
    float map_x;       /* 540: the ship on that plane, in cells: 0 to 28 across */
    float map_y;       /* 544: and 0 to 24 down */
    int32_t map_story; /* 548: script_byte_variables[6] >= 14, when cells of state 11 read as 7
                        * (before it, 7 reads as 0; worldmap_cell_state_at) */
    uint32_t reserved[6];      /* 552 */
    /* On foot: the field's own map (the minimap the game draws at the bottom right). */
    uint32_t field_map;  /* 576: bumped when the map's pictures change (nativeReadCompanionFieldMap); 0 none */
    int32_t field_w;     /* 580: the pictures' size in texels */
    int32_t field_h;     /* 584 */
    uint32_t field_flags; /* 588: FIELD_* */
    float field_x;       /* 592: the player on the map, 0 to 1 across */
    float field_y;       /* 596: and 0 to 1 down */
    float field_dx;      /* 600: the way the player faces on the map, a unit vector */
    float field_dy;      /* 604 */
    float field_tx;      /* 608: the destination dot, 0 to 1 */
    float field_ty;      /* 612 */
    uint32_t reserved2[6];     /* 616 */
    CompanionNote notes[SKIES_MOD_NOTES_SHOWN]; /* 640: on foot, what a mod says of its room (mod_places.h) */
} SkiesCompanionSnapshot;  /* 832 */

/* A note's mark; an empty place has none. */
enum { NOTE_NONE = 0, NOTE_HEADING = 1, NOTE_OPEN = 2, NOTE_DONE = 3 };

/* What the field map's fields hold (field_flags). */
enum {
    FIELD_PLAYER = 1u << 0, /* field_x, field_y */
    FIELD_FACING = 1u << 1, /* field_dx, field_dy */
    FIELD_TARGET = 1u << 2  /* field_tx, field_ty */
};

/* The touch buttons' state (deck). */
enum {
    DECK_FAST_ON = 1u << 0,       /* the fast-forward button is on */
    DECK_SAVE_ENABLED = 1u << 1,  /* save anywhere is on (--save-anywhere) */
    DECK_SAVE_READY = 1u << 2,    /* and a save could be asked for now */
    DECK_ENCOUNTERS_ON = 1u << 3, /* random battles are on (the cheats menu's toggles) */
    DECK_SCENE = 1u << 4          /* on foot or in the skies, the player has no free control: a
                                   * cutscene, a dialogue or a menu (the bottom screen dims) */
};

/* The touch buttons' commands (nativeCompanionCommand), applied on the game thread. */
enum {
    COMMAND_FAST_TOGGLE = 1,
    COMMAND_SAVE = 2,
    COMMAND_ENCOUNTERS_TOGGLE = 3
};

_Static_assert(sizeof(CompanionMember) == 28, "CompanionMember is 28 bytes");
_Static_assert(sizeof(CompanionEnemy) == 40, "CompanionEnemy is 40 bytes");
_Static_assert(offsetof(SkiesCompanionSnapshot, place) == 48, "place at 48");
_Static_assert(offsetof(SkiesCompanionSnapshot, pictures) == 76, "pictures at 76");
_Static_assert(offsetof(SkiesCompanionSnapshot, party) == 80, "party at 80");
_Static_assert(offsetof(SkiesCompanionSnapshot, enemies) == 192, "enemies at 192");
_Static_assert(offsetof(SkiesCompanionSnapshot, deck) == 512, "deck at 512");
_Static_assert(offsetof(SkiesCompanionSnapshot, ship_hp) == 520, "ship_hp at 520");
_Static_assert(offsetof(SkiesCompanionSnapshot, map) == 536, "map at 536");
_Static_assert(offsetof(SkiesCompanionSnapshot, field_map) == 576, "field_map at 576");
_Static_assert(offsetof(SkiesCompanionSnapshot, field_x) == 592, "field_x at 592");
_Static_assert(offsetof(SkiesCompanionSnapshot, field_tx) == 608, "field_tx at 608");
_Static_assert(offsetof(SkiesCompanionSnapshot, notes) == 640, "notes at 640");
_Static_assert(sizeof(CompanionNote) == 32, "CompanionNote is 32 bytes");
_Static_assert(sizeof(SkiesCompanionSnapshot) == 832, "the snapshot is 832 bytes");

/* The game's state read here. */
extern SkiesBattleMember *battle_members[]; /* host pointers, slots 0-3 the party, 4-11 enemies */
/* A ship battle (as src/features/cheats/easy_battles.c reads it; docs/game/ship-battles.md). */
extern unsigned char shared_party_record[]; /* the crew's spirit: s16 at +0x08, maximum at +0x06 */
extern CrewEntry ship_crew_entries[];       /* the HP each ship's screen shows, by ship id */
extern int32_t ship_crew_entry_count;
extern int32_t party_ship_id;
extern int32_t enemy_ship_id;
extern int32_t main_mode;
extern unsigned char party_route[]; /* +4: the route id, +8: its letter */
extern void *ship_battle_table;     /* made for a ship battle */
int stage_is_open_sky(void);        /* src/game/field/map_cells.c (s32) */
int warp_menu_entry_count(void);    /* src/game/field/field_data.c */
typedef struct CompanionRouteName {
    int16_t route;
    int8_t letter;
    uint8_t pad;
    GuestPtr name;
} CompanionRouteName;
extern CompanionRouteName route_names[]; /* the warp list's routes (field_runtime.c RouteLookup) */
extern int8_t script_byte_variables[];   /* +0x2C: the scene's save location */
extern uint32_t event_flag_bits[];         /* the story's flags */
extern char *const save_place_names[];       /* the save list's place names, by save location */
#define COMPANION_SAVE_PLACES 75         /* save_place_names's entries (config/retail_data.json) */
/* The member's name-tag texture: its model's secondary list and the entry (member_textures.c). */
void *battle_member_find_secondary_texture(int index_wide, int16_t *result_out);
int battle_character_id_exists(int index_wide); /* character_state.c: the slot's battle object is made */

/* The enemies' names, as the battle draws them: the US game has them only as pictures, in the
 * bottom half of each enemy's 64x64 RGB5A3 tag texture (portrait above; docs/language.md). The
 * status window cuts out rows 32-47 whole and the left half of rows 48-63 and draws them side
 * by side (status_window_draw_number_strip), so the name is a 96x16 picture. It is decoded here
 * when a slot's texture changes, into ARGB words for Android's Bitmap, and read through
 * nativeReadCompanionPictures; the snapshot's `pictures` count says when to read it again. */
#define PICTURE_W 96
#define PICTURE_H 16
#define PICTURE_WORDS (PICTURE_W * PICTURE_H)
#define GX_TF_RGB5A3 5
#define TEXTURE_BOUND 0x200000u /* TextureName.flags_04: record_08 is a cache record */

static uint32_t pictures[8][PICTURE_WORDS];
static uint32_t picture_keys[8];  /* the texels' guest address each picture came from, 0 none */
static uint32_t pictures_count;   /* bumped on each change */
static uint32_t pictures_seq;     /* odd while the game thread writes pictures */
static int picture_warned;

static int enabled;
static int started;
static uint32_t frames;
static SkiesCompanionSnapshot shown; /* what the reader copies */

/* Commands from the UI thread: a single-producer, single-consumer ring. */
#define COMMANDS 16
static int32_t commands[COMMANDS];
static uint32_t commands_head; /* written by the UI thread */
static uint32_t commands_tail; /* written by the game thread */

/* The world map's region cells (/field/wmaparea.BIN: three maps of 28 by 24 cells), which the
 * game loads only while the save menu is open. The companion reads its own copy straight from
 * the disc image on a thread of its own (skies_disc_read), never through the game's DVD reads,
 * whose timing follows the console's (decision 0015). */
/* On the world map (route 99) a save's location is 0x3C, the region by the ship's place,
 * whatever the scene's byte holds (the save request's save_at_world_map, shot_effects.c). */
#define WORLD_MAP_ROUTE 99
#define WORLD_MAP_LOCATION 0x3C
#define REGION_FILE "field/wmaparea.BIN"
#define REGION_BYTES (3 * 28 * 24)
static char disc_path[1024];
static uint8_t regions[REGION_BYTES];
static int regions_state; /* 0 not asked, 1 reading, 2 read, 3 failed (atomic) */

extern FieldActor *player_actor; /* the player actor: on the world map, the ship */
int worldmap_region_code_at_player(unsigned char *table); /* world_map_screen.c (s32, u8 *) */

/* A cell's state as a save location (worldmap_region_code_at_player's table; 15 reads as 12's). */
static const signed char region_codes[16] = {0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43,
                                             0x44, 0x45, 0x46, 0x47, 0x4A, 0x49, 0x48, 0x4A};

void skies_companion_disc(const char *path) { snprintf(disc_path, sizeof(disc_path), "%s", path ? path : ""); }

static int SDLCALL read_regions(void *unused) {
    SkiesDisc *disc = skies_disc_open(disc_path);
    size_t length = 0;
    unsigned char *data = disc != NULL ? skies_disc_read(disc, REGION_FILE, &length) : NULL;
    int state = 3;
    (void)unused;
    if (data != NULL && length == REGION_BYTES) {
        memcpy(regions, data, REGION_BYTES);
        state = 2;
    } else {
        skies_log(SKIES_LOG_INFO, MODULE, "the world map's regions (%s) could not be read: %s", REGION_FILE,
                  disc == NULL ? "the disc did not open" : data == NULL ? "no such file" : "not the expected size");
    }
    free(data);
    skies_disc_close(disc);
    __atomic_store_n(&regions_state, state, __ATOMIC_RELEASE);
    return 0;
}

/* The save list's place for save location `location`, or -1: 60 and above stand for the world
 * map, where the save menu looks the region up by where the ship is
 * (card_menu_state_load_resources); -1 until the regions are read. */
static int place_location(int location) {
    const int state = __atomic_load_n(&regions_state, __ATOMIC_ACQUIRE);
    if (location < 60) {
        return location;
    }
    if (state == 0 && disc_path[0] != 0) {
        SDL_Thread *thread;
        __atomic_store_n(&regions_state, 1, __ATOMIC_RELAXED);
        thread = SDL_CreateThread(read_regions, "Companion regions", NULL);
        if (thread != NULL) {
            SDL_DetachThread(thread);
        } else {
            __atomic_store_n(&regions_state, 3, __ATOMIC_RELAXED);
        }
        return -1;
    }
    return state == 2 && player_actor != NULL ? worldmap_region_code_at_player(regions) : -1;
}

/* Where the ship is on the world map's plane, in cells, as worldmap_region_code_at_player
 * works out the cell it looks up (the same origins, scales and clamps, before the cell's
 * rounding down). Returns the plane, or -1. */
static int map_position(float *cell_x, float *cell_y) {
    const int plane = script_byte_variables[0x30];
    float scale, x_origin, z_origin, x, z, map_x, map_z;
    switch (plane) {
    case 0: scale = 18.0f; x_origin = 228.0f; z_origin = 372.0f; break;
    case 1: scale = 28.0f; x_origin = 292.0f; z_origin = 308.0f; break;
    case 2: scale = 37.0f; x_origin = 260.0f; z_origin = 308.0f; break;
    default: return -1;
    }
    if (player_actor == NULL || __atomic_load_n(&regions_state, __ATOMIC_ACQUIRE) != 2) {
        return -1;
    }
    x = player_actor->position.x;
    z = player_actor->position.z;
    if (plane == 2 && z < -4800.0f && z > -7200.0f) {
        z = 7200.0f + (7200.0f + z);
    }
    map_x = (x_origin - (x / scale - 16.0f)) - 8.0f;
    map_z = (z_origin - (z / scale - 16.0f)) - 16.0f;
    if (plane == 2) {
        map_x = map_x < 36.0f ? 36.0f : map_x > 484.0f ? 484.0f : map_x;
        map_z = map_z < 52.0f ? 52.0f : map_z > 436.0f ? 436.0f : map_z;
    }
    *cell_x = (map_x - 36.0f) / 16.0f;
    *cell_y = (map_z - 53.0f) / 16.0f;
    return plane;
}

/* The field's own map, on foot: the minimap the game draws at the bottom right of a town or a
 * dungeon (minimap_task, route_markers.c; docs/game). A map record ("kmap") has a texture list:
 * entry 0 the bottom layer, entry 1 the map, which the game copies into a front image of its own
 * and blanks except for the 16x16 cells the player has walked near (map_texture_copy_visited),
 * so the map fills in as the player explores. The companion decodes both layers into ARGB when
 * the front image changes and hands them over with nativeReadCompanionFieldMap (its own seqlock;
 * the snapshot's field_map count says when to read again). The player's place and facing and
 * the destination dot are worked out each frame as the game's draw does (map_marker_draw_oriented,
 * minimap_task), as fractions of the map's 128x128 square. Nothing here writes the game's
 * state; the game's own Z toggle still hides the top screen's map. */
#define FIELD_MAP_MAX 256 /* texels across and down; the game's maps are 128 */
static uint32_t rgb5a3(const uint8_t *at);
#define GX_TF_I4 0
#define GX_TF_I8 1
#define GX_TF_IA4 2
#define GX_TF_IA8 3
#define GX_TF_RGB565 4
#define GX_TF_RGBA8 6
#define GX_TF_CMPR 14
#define MAP_ACTOR_RECORD 0x1C8 /* GuestPtr: the field record (+0x10 parameters, +0x20 textures) */
#define MAP_ACTOR_FRONT 0x260  /* GuestPtr: the front image (the visited cells), or 0 */

static uint32_t field_layers[2][FIELD_MAP_MAX * FIELD_MAP_MAX];
static int field_layer_w, field_layer_h;
static uint32_t field_map_count; /* bumped on each change; 0 until there has been a map */
static uint32_t field_map_seq;   /* odd while the game thread writes the layers */
static uint64_t field_map_key;   /* what the layers were decoded from */
static int field_map_warned;
static int field_map_route = -1, field_map_letter; /* the route the last map was taken on */
static SkiesCompanionSnapshot field_held;          /* its marker, kept through a dialogue */

extern void *skies_minimap_drawn;      /* the map's actor minimap_task drew this tick (route_markers.c) */
extern Vec3f minimap_destination;      /* the destination dot (minimap_destination_set) */
extern int32_t minimap_destination_colour; /* 0 until a script sets the dot */
void minimap_point_from_world(int32_t mode, void *state, float *out_x, float *out_y, float x, float y, float z);
void render_matrix_set_identity(void *matrix);
void render_matrix_rotate_zyx(void *matrix, int32_t x, int32_t y, int32_t z);
void render_matrix_transform_direction(void *matrix, const void *source, void *destination);

/* The map record's parameter n (1-based), or 0 when its list is shorter (STATE_PARAM in
 * route_markers.c): {count, words...}. */
static uint32_t map_parameter(const unsigned char *actor, int n) {
    const GuestPtr record = *(const GuestPtr *)(actor + MAP_ACTOR_RECORD);
    GuestPtr parameters;
    const uint32_t *list;
    if (record == 0) {
        return 0;
    }
    parameters = *(const GuestPtr *)((const unsigned char *)HOST(record) + 0x10);
    if (parameters == 0) {
        return 0;
    }
    list = (const uint32_t *)HOST(parameters);
    return list != NULL && (int32_t)list[0] > n - 1 ? list[n] : 0;
}

/* Texture `index` of the map record's list (entry 0 the bottom layer, 1 the map), or NULL. */
static const TextureImage *map_texture(const unsigned char *actor, unsigned index) {
    const GuestPtr record = *(const GuestPtr *)(actor + MAP_ACTOR_RECORD);
    GuestPtr textures;
    const TextureList *list;
    const TextureName *names;
    const TextureRecord *cached;
    if (record == 0) {
        return NULL;
    }
    textures = *(const GuestPtr *)((const unsigned char *)HOST(record) + 0x20);
    if (textures == 0) {
        return NULL;
    }
    list = (const TextureList *)HOST(textures);
    if (list == NULL || list->names_00 == 0 || index >= list->count_04) {
        return NULL;
    }
    names = (const TextureName *)HOST(list->names_00);
    if ((names[index].flags_04 & TEXTURE_BOUND) == 0 || names[index].record_08 == 0) {
        return NULL;
    }
    cached = (const TextureRecord *)HOST(names[index].record_08);
    if (cached->slot_0C == 0) {
        return NULL;
    }
    return &((const TextureSlot *)HOST(cached->slot_0C))->image_04;
}

static uint32_t argb_565(unsigned v) {
    const unsigned r = (v >> 11) & 31, g = (v >> 5) & 63, b = v & 31;
    return 0xFF000000u | (((r << 3) | (r >> 2)) << 16) | (((g << 2) | (g >> 4)) << 8) | ((b << 3) | (b >> 2));
}

/* Texel (x, y) of a w-wide GameCube texture of `format`, as ARGB; 0 for a format not read here. */
static uint32_t gx_texel(const uint8_t *data, unsigned format, int w, int x, int y) {
    const int tiles8 = (w + 7) / 8, tiles4 = (w + 3) / 4;
    switch (format) {
    case GX_TF_I4: {
        const int i = (y & 7) * 8 + (x & 7);
        const uint8_t byte = data[((y >> 3) * tiles8 + (x >> 3)) * 32 + i / 2];
        const unsigned v = ((i & 1) ? byte & 15 : byte >> 4) * 17;
        return (v << 24) | (v << 16) | (v << 8) | v;
    }
    case GX_TF_I8: {
        const unsigned v = data[((y >> 2) * tiles8 + (x >> 3)) * 32 + (y & 3) * 8 + (x & 7)];
        return (v << 24) | (v << 16) | (v << 8) | v;
    }
    case GX_TF_IA4: {
        const uint8_t byte = data[((y >> 2) * tiles8 + (x >> 3)) * 32 + (y & 3) * 8 + (x & 7)];
        const unsigned a = (byte >> 4) * 17, v = (byte & 15) * 17;
        return (a << 24) | (v << 16) | (v << 8) | v;
    }
    case GX_TF_IA8: {
        const uint8_t *at = data + ((y >> 2) * tiles4 + (x >> 2)) * 32 + ((y & 3) * 4 + (x & 3)) * 2;
        return ((unsigned)at[0] << 24) | ((unsigned)at[1] << 16) | ((unsigned)at[1] << 8) | at[1];
    }
    case GX_TF_RGB565: {
        const uint8_t *at = data + ((y >> 2) * tiles4 + (x >> 2)) * 32 + ((y & 3) * 4 + (x & 3)) * 2;
        return argb_565(((unsigned)at[0] << 8) | at[1]);
    }
    case GX_TF_RGB5A3:
        return rgb5a3(data + ((y >> 2) * tiles4 + (x >> 2)) * 32 + ((y & 3) * 4 + (x & 3)) * 2);
    case GX_TF_RGBA8: {
        const uint8_t *tile = data + ((y >> 2) * tiles4 + (x >> 2)) * 64;
        const int i = ((y & 3) * 4 + (x & 3)) * 2;
        return ((unsigned)tile[i] << 24) | ((unsigned)tile[i + 1] << 16) | ((unsigned)tile[32 + i] << 8) |
               tile[32 + i + 1];
    }
    case GX_TF_CMPR: {
        const uint8_t *block = data + ((y >> 3) * tiles8 + (x >> 3)) * 32 + (((y & 7) >> 2) * 2 + ((x & 7) >> 2)) * 8;
        const unsigned c0 = ((unsigned)block[0] << 8) | block[1], c1 = ((unsigned)block[2] << 8) | block[3];
        const unsigned index = (block[4 + (y & 3)] >> (6 - 2 * (x & 3))) & 3;
        const uint32_t a = argb_565(c0), b = argb_565(c1);
        int k;
        uint32_t out = 0xFF000000u;
        if (index == 0) {
            return a;
        }
        if (index == 1) {
            return b;
        }
        if (c0 <= c1 && index == 3) {
            return 0; /* transparent */
        }
        for (k = 0; k < 24; k += 8) {
            const unsigned ca = (a >> k) & 255, cb = (b >> k) & 255;
            const unsigned mixed = c0 > c1 ? (index == 2 ? (2 * ca + cb) / 3 : (ca + 2 * cb) / 3) : (ca + cb) / 2;
            out |= mixed << k;
        }
        return out;
    }
    default:
        return 0;
    }
}

static int gx_format_read(unsigned format) {
    return format <= GX_TF_RGBA8 || format == GX_TF_CMPR;
}

/* The actor of the map the minimap task drew since the last frame, or NULL; taken once a frame,
 * so it is only ever one the task has just drawn. The game's own minimap_slots and
 * minimap_active_task are not read: after a room change they can point at a freed task
 * (minimap_task's state 0xFF frees it without clearing them), and warping into a mod's room
 * crashed on one (2026-12-19). */
static const unsigned char *field_map_take_drawn(void) {
    const unsigned char *actor = (const unsigned char *)skies_minimap_drawn;
    skies_minimap_drawn = NULL;
    return actor;
}

static uint64_t hash_bytes(uint64_t hash, const void *data, size_t length) {
    const uint32_t *words = (const uint32_t *)data;
    size_t i;
    for (i = 0; i < length / 4; i++) {
        hash = (hash ^ words[i]) * 0x100000001B3ull;
    }
    return hash;
}

/* Decodes the map's layers when what they come from has changed. Returns 0 when the map can't be read. */
static int field_map_pictures(const unsigned char *actor) {
    const TextureImage *bottom = map_texture(actor, 0);
    const TextureImage *top = map_texture(actor, 1);
    const GuestPtr front = *(const GuestPtr *)(actor + MAP_ACTOR_FRONT);
    const uint8_t *bottom_data, *top_data;
    unsigned w, h;
    uint64_t key = 0xCBF29CE484222325ull;
    int layer, x, y;
    if (bottom == NULL || bottom->data_1C == 0) {
        return 0;
    }
    w = bottom->width_0C;
    h = bottom->height_10;
    if (w == 0 || h == 0 || w > FIELD_MAP_MAX || h > FIELD_MAP_MAX || !gx_format_read(bottom->format_00 & 0xFF) ||
        (top != NULL && (top->width_0C != w || top->height_10 != h || !gx_format_read(top->format_00 & 0xFF)))) {
        if (!field_map_warned) {
            field_map_warned = 1;
            skies_log(SKIES_LOG_INFO, MODULE, "the field map is format %u, %ux%u (map %u, %ux%u): not drawn",
                      bottom->format_00 & 0xFF, w, h, top != NULL ? top->format_00 & 0xFF : 0,
                      top != NULL ? top->width_0C : 0, top != NULL ? top->height_10 : 0);
        }
        return 0;
    }
    bottom_data = (const uint8_t *)HOST(bottom->data_1C);
    top_data = top == NULL ? NULL : front != 0 ? (const uint8_t *)HOST(front) : (const uint8_t *)HOST(top->data_1C);
    key = hash_bytes(key, &actor, sizeof(actor));
    key = hash_bytes(key, &bottom->data_1C, sizeof(bottom->data_1C));
    key = hash_bytes(key, &bottom->format_00, sizeof(bottom->format_00));
    if (top_data != NULL) {
        /* The front image is 16 bits a texel (map_texture_copy_visited copies halfwords). */
        key = hash_bytes(key, top_data, (size_t)w * h * 2);
    }
    if (key == field_map_key && field_map_count != 0) {
        return 1;
    }
    __atomic_store_n(&field_map_seq, field_map_seq + 1, __ATOMIC_RELAXED);
    __atomic_thread_fence(__ATOMIC_RELEASE);
    for (layer = 0; layer < 2; layer++) {
        const uint8_t *data = layer == 0 ? bottom_data : top_data;
        const unsigned format = (layer == 0 ? bottom : top) != NULL ? (layer == 0 ? bottom : top)->format_00 & 0xFF : 0;
        for (y = 0; y < (int)h; y++) {
            for (x = 0; x < (int)w; x++) {
                field_layers[layer][y * w + x] = data != NULL ? gx_texel(data, format, (int)w, x, y) : 0;
            }
        }
    }
    field_layer_w = (int)w;
    field_layer_h = (int)h;
    field_map_key = key;
    field_map_count++;
    if (field_map_count == 1) {
        skies_log(SKIES_LOG_INFO, MODULE, "the field map: %ux%u, format %u over %u%s", w, h,
                  top != NULL ? top->format_00 & 0xFF : 0, bottom->format_00 & 0xFF,
                  front != 0 ? ", filled in as the player explores" : "");
    }
    __atomic_thread_fence(__ATOMIC_RELEASE);
    __atomic_store_n(&field_map_seq, field_map_seq + 1, __ATOMIC_RELEASE);
    return 1;
}

/* A world position on the map as the marker's draw places it (map_marker_draw_oriented): the
 * record's projection (parameter 14) and offsets (9 to 13), turned by parameter 15 degrees about
 * the map's middle; as fractions of the 128x128 square the map is drawn in (minimap_layer_draw). */
static void field_map_point(const unsigned char *actor, float x, float y, float z, int turned, float *u, float *v) {
    const int32_t left = (int32_t)map_parameter(actor, 11), top = (int32_t)map_parameter(actor, 12);
    const float x_offset = 64.0f + (float)left, z_offset = 64.0f + (float)top;
    float matrix[4][4];
    Vec3f position, out;
    float px = 0.0f, pz = 0.0f;
    minimap_point_from_world((int32_t)map_parameter(actor, 14), (void *)actor, &px, &pz, x, y, z);
    if (turned) {
        position.x = px - x_offset;
        position.y = 0.0f;
        position.z = pz - z_offset;
        render_matrix_set_identity(matrix);
        render_matrix_rotate_zyx(matrix, 0, (int32_t)(182.04445f * (float)map_parameter(actor, 15)), 0);
        render_matrix_transform_direction(matrix, &position, &out);
        px = out.x + x_offset;
        pz = out.z + z_offset;
    }
    *u = (px - (float)left) / 128.0f;
    *v = (pz - (float)top) / 128.0f;
}

/* The field map's fields of the snapshot. */
static void fill_field_map(SkiesCompanionSnapshot *s) {
    const unsigned char *drawn = field_map_take_drawn(); /* every frame, whatever the mode */
    const unsigned char *actor = s->kind == COMPANION_FIELD ? drawn : NULL;
    s->field_flags = 0;
    s->field_x = s->field_y = s->field_dx = s->field_dy = s->field_tx = s->field_ty = 0.0f;
    if (actor == NULL || !field_map_pictures(actor)) {
        /* A dialogue or a scene can stop the map's task for a while, and a battle reloads the room:
         * keep the last map (the decoded copy, nothing of the game's) while the party stays on the
         * same route. */
        if (s->kind == COMPANION_FIELD && field_map_route == s->route && field_map_letter == s->letter &&
            field_map_count != 0) {
            s->field_map = field_map_count;
            s->field_w = field_layer_w;
            s->field_h = field_layer_h;
            s->field_flags = field_held.field_flags;
            s->field_x = field_held.field_x;
            s->field_y = field_held.field_y;
            s->field_dx = field_held.field_dx;
            s->field_dy = field_held.field_dy;
            s->field_tx = field_held.field_tx;
            s->field_ty = field_held.field_ty;
            return;
        }
        s->field_map = 0;
        s->field_w = s->field_h = 0;
        if (s->kind != COMPANION_BATTLE) {
            field_map_route = -1; /* a battle comes back to the room it left, which keeps its map */
        }
        return;
    }
    s->field_map = field_map_count;
    s->field_w = field_layer_w;
    s->field_h = field_layer_h;
    if (player_actor != NULL) {
        const float x = player_actor->position.x, y = player_actor->position.y, z = player_actor->position.z;
        const float turn = (float)(player_actor->angle_u32 & 0xFFFF) * (6.2831853f / 65536.0f);
        float ahead_u, ahead_v, dx, dy, length;
        field_map_point(actor, x, y, z, 1, &s->field_x, &s->field_y);
        s->field_flags |= FIELD_PLAYER;
        /* The facing: a point a little ahead (yaw is atan2(x, z): angle_yaw_of_xz), put on the map the
         * same way. Checked on the Thor against the way the player walks on the map and the top
         * screen's marker (a wedge whose narrow end points ahead). */
        field_map_point(actor, x + 8.0f * sinf(turn), y, z + 8.0f * cosf(turn), 1, &ahead_u, &ahead_v);
        dx = ahead_u - s->field_x;
        dy = ahead_v - s->field_y;
        if (map_parameter(actor, 14) != 0) {
            dy = 0.0f; /* a side-on map: the game's marker only faces left or right */
        }
        length = sqrtf(dx * dx + dy * dy);
        if (length > 1e-5f) {
            s->field_dx = dx / length;
            s->field_dy = dy / length;
            s->field_flags |= FIELD_FACING;
        }
    }
    if (((uint32_t)minimap_destination_colour >> 24) != 0) {
        /* minimap_task draws the dot with the projection alone, not turned. */
        field_map_point(actor, minimap_destination.x, minimap_destination.y, minimap_destination.z, 0, &s->field_tx,
                        &s->field_ty);
        s->field_flags |= FIELD_TARGET;
    }
    field_map_route = s->route;
    field_map_letter = s->letter;
    field_held = *s;
}

int skies_companion_configure(void) {
    enabled = 1;
    skies_log(SKIES_LOG_INFO, MODULE, "the second screen's companion is on");
    return 1;
}

int skies_companion_enabled(void) { return enabled; }

/* A plain-text copy of a game string (ASCII only), or an empty one. */
static void copy_text(char *out, size_t size, const char *text, size_t length) {
    size_t i;
    for (i = 0; i + 1 < size && i < length && text[i] != 0; i++) {
        unsigned char c = (unsigned char)text[i];
        if (c < 0x20 || c > 0x7E) {
            break;
        }
        out[i] = (char)c;
    }
    out[i] = 0;
}

static void find_place(char *out, size_t size, int route, int letter) {
    int count = warp_menu_entry_count();
    int i;
    out[0] = 0;
    for (i = 0; i < count; i++) {
        if (route_names[i].route == route && route_names[i].letter == letter) {
            const char *name = route_names[i].name != 0 ? (const char *)HOST(route_names[i].name) : NULL;
            if (name != NULL) {
                copy_text(out, size, name, size);
            }
            return;
        }
    }
}

/* One RGB5A3 texel (big-endian, as the console reads it) as ARGB. */
static uint32_t rgb5a3(const uint8_t *at) {
    const unsigned v = ((unsigned)at[0] << 8) | at[1];
    unsigned a, r, g, b;
    if (v & 0x8000u) {
        a = 255;
        r = (v >> 10) & 31;
        g = (v >> 5) & 31;
        b = v & 31;
        r = (r << 3) | (r >> 2);
        g = (g << 3) | (g >> 2);
        b = (b << 3) | (b >> 2);
    } else {
        a = (v >> 12) & 7;
        a = (a << 5) | (a << 2) | (a >> 1);
        r = ((v >> 8) & 15) * 17;
        g = ((v >> 4) & 15) * 17;
        b = (v & 15) * 17;
    }
    return (a << 24) | (r << 16) | (g << 8) | b;
}

/* The texel (x, y) of a 64-wide RGB5A3 image: 4x4 tiles of 32 bytes, row by row. */
static uint32_t texel(const uint8_t *data, int x, int y) {
    const int tile = (y >> 2) * (64 / 4) + (x >> 2);
    return rgb5a3(data + tile * 32 + ((y & 3) * 4 + (x & 3)) * 2);
}

/* The name-tag image of battle slot `slot`, or NULL (not loaded or not the expected kind). */
static const TextureImage *tag_image(int slot) {
    int16_t index = -1;
    const TextureList *list = NULL;
    const TextureName *entries;
    const TextureRecord *record;
    const TextureSlot *cached;
    if (!battle_character_id_exists(slot)) {
        return NULL; /* the lookup would fall back to member 0's object, or to none */
    }
    list = (const TextureList *)battle_member_find_secondary_texture(slot, &index);
    if (list == NULL || index < 0 || (unsigned)index >= list->count_04 || list->names_00 == 0) {
        return NULL;
    }
    entries = (const TextureName *)HOST(list->names_00);
    if ((entries[index].flags_04 & TEXTURE_BOUND) == 0 || entries[index].record_08 == 0) {
        return NULL;
    }
    record = (const TextureRecord *)HOST(entries[index].record_08);
    if (record->slot_0C == 0) {
        return NULL;
    }
    cached = (const TextureSlot *)HOST(record->slot_0C);
    if ((cached->image_04.format_00 & 0xFF) != GX_TF_RGB5A3 || cached->image_04.width_0C != 64 ||
        cached->image_04.height_10 != 64 || cached->image_04.data_1C == 0) {
        if (!picture_warned) {
            picture_warned = 1;
            skies_log(SKIES_LOG_INFO, MODULE, "slot %d's name tag is format %u, %ux%u: not drawn", slot,
                      cached->image_04.format_00 & 0xFF, cached->image_04.width_0C, cached->image_04.height_10);
        }
        return NULL;
    }
    return &cached->image_04;
}

/* The id of a crew entry's ship: its task's actor (slot 0, host +0x28) at +0x17A. */
static int crew_id(const CrewEntry *entry) {
    unsigned char *actor;
    if (entry->task_00 == 0) {
        return -1;
    }
    actor = *(unsigned char **)((unsigned char *)entry->task_00 + 0x28);
    return actor != 0 ? *(uint16_t *)(actor + 0x17A) : -1;
}

/* A ship battle: both ships' HP and the crew's spirit. */
static void fill_ship_battle(SkiesCompanionSnapshot *s) {
    int i;
    for (i = 0; i < ship_crew_entry_count && i < 8; i++) {
        const CrewEntry *entry = &ship_crew_entries[i];
        const int id = crew_id(entry);
        if (id < 0) {
            continue;
        }
        if (id == party_ship_id) {
            s->ship_hp = entry->value_08;
            s->ship_hp_max = entry->maximum_0C;
        } else if (id == enemy_ship_id) {
            s->enemy_ship_hp = entry->value_08;
            s->enemy_ship_hp_max = entry->maximum_0C;
        }
    }
    s->spirit = *(const int16_t *)(shared_party_record + 0x08);
    s->spirit_max = *(const int16_t *)(shared_party_record + 0x06);
}

/* Brings enemy i's name picture up to date; returns whether there is one. */
static int update_picture(int i, int present) {
    const TextureImage *image = present ? tag_image(4 + i) : NULL;
    const uint32_t key = image != NULL ? (uint32_t)image->data_1C : 0;
    if (key != picture_keys[i]) {
        __atomic_store_n(&pictures_seq, pictures_seq + 1, __ATOMIC_RELAXED);
        __atomic_thread_fence(__ATOMIC_RELEASE);
        if (image != NULL) {
            const uint8_t *data = (const uint8_t *)HOST(image->data_1C);
            int x, y;
            for (y = 0; y < PICTURE_H; y++) {
                for (x = 0; x < 64; x++) {
                    pictures[i][y * PICTURE_W + x] = texel(data, x, 32 + y);
                }
                for (x = 0; x < 32; x++) {
                    pictures[i][y * PICTURE_W + 64 + x] = texel(data, x, 48 + y);
                }
            }
        }
        picture_keys[i] = key;
        pictures_count++;
        __atomic_thread_fence(__ATOMIC_RELEASE);
        __atomic_store_n(&pictures_seq, pictures_seq + 1, __ATOMIC_RELEASE);
    }
    return key != 0;
}

static void fill(SkiesCompanionSnapshot *s) {
    int route = 0;
    int i;
    const int battle = main_mode == MAIN_MODE_BATTLE && battle_running();

    memcpy(&route, party_route + 4, sizeof(route));
    s->magic = SKIES_COMPANION_MAGIC;
    s->version = SKIES_COMPANION_VERSION;
    s->frame = frames;
    s->main_mode = main_mode;
    s->route = route;
    s->letter = (signed char)party_route[8];
    s->gold = game_progress.gold;
    switch (main_mode) {
    case MAIN_MODE_TITLE:
        s->kind = COMPANION_TITLE;
        break;
    case MAIN_MODE_FIELD:
        s->kind = route >= 500 && ship_battle_table != NULL ? COMPANION_SHIP_BATTLE
                  : stage_is_open_sky()                     ? COMPANION_SKY
                                                            : COMPANION_FIELD;
        break;
    case MAIN_MODE_BATTLE:
        s->kind = COMPANION_BATTLE;
        break;
    case MAIN_MODE_ENDING:
        s->kind = COMPANION_ENDING;
        break;
    default:
        s->kind = COMPANION_NONE;
        break;
    }
    if (s->kind == COMPANION_FIELD || s->kind == COMPANION_SKY) {
        /* The name the save list would give a save made here (the scene's save location,
         * as save_anywhere.c passes it to card_menu_open_to_save; on the open sky the region
         * the ship is over, place_location); scenes without one use the warp list's name. */
        const char *added = skies_mod_place(route);
        const int location = added != NULL ? -1
                             : place_location(route == WORLD_MAP_ROUTE ? WORLD_MAP_LOCATION : script_byte_variables[0x2C]);
        s->place[0] = 0;
        if (added != NULL) {
            /* A route a mod adds keeps the name the mod gives it: the scene's save
             * location is still the room's the player came from. */
            copy_text(s->place, sizeof(s->place), added, sizeof(s->place));
        } else if (location >= 0 && location < COMPANION_SAVE_PLACES &&
            save_place_names[location] != NULL) {
            copy_text(s->place, sizeof(s->place), save_place_names[location], sizeof(s->place));
        }
        if (s->place[0] == 0) {
            find_place(s->place, sizeof(s->place), route, s->letter);
        }
    }
    memset(s->notes, 0, sizeof(s->notes));
    if (s->kind == COMPANION_FIELD) {
        const SkiesModNote *notes[SKIES_MOD_NOTES_SHOWN];
        const int count = skies_mod_notes(route, s->letter, notes, SKIES_MOD_NOTES_SHOWN);
        for (i = 0; i < count; i++) {
            const int flag = notes[i]->flag;
            s->notes[i].mark = flag < 0 ? NOTE_HEADING
                               : ((event_flag_bits[flag >> 5] >> (flag & 31)) & 1u) != 0 ? NOTE_DONE
                                                                                          : NOTE_OPEN;
            copy_text(s->notes[i].text, sizeof(s->notes[i].text), notes[i]->text, sizeof(s->notes[i].text));
        }
    }
    if (s->kind != COMPANION_FIELD && s->kind != COMPANION_SKY && s->kind != COMPANION_BATTLE) { /* a battle keeps the place it was fought in */
        s->place[0] = 0;
    }

    for (i = 0; i < 4; i++) {
        CompanionMember *m = &s->party[i];
        const int character = s->kind == COMPANION_NONE || s->kind == COMPANION_TITLE ? -1 : game_progress.party[i];
        memset(m, 0, sizeof(*m));
        m->character = (int16_t)character;
        if (character < 0 || character >= 8) {
            m->character = -1;
            continue;
        }
        const CharacterRecord *record = &game_progress.characters[character];
        copy_text(m->name, sizeof(m->name), record->name, sizeof(record->name));
        m->level = record->level;
        m->hp = record->hp;
        m->hp_max = record->max_hp;
        m->mp = record->mp;
        m->mp_max = record->max_mp;
        if (battle && battle_slot_character(i) == character) {
            int maximum = 0;
            m->hp = (int16_t)battle_slot_hp(i, &maximum);
            m->hp_max = (int16_t)maximum;
            m->status = battle_slot_flags(i);
        }
    }

    s->spirit = 0;
    s->spirit_max = 0;
    s->enemy_count = 0;
    memset(s->enemies, 0, sizeof(s->enemies));
    if (!battle) {
        for (i = 0; i < 8; i++) {
            update_picture(i, 0);
        }
    }
    if (battle) {
        int limit = 0;
        s->spirit = battle_spirit(&limit);
        s->spirit_max = limit;
        for (i = 0; i < 8; i++) {
            const int slot = 4 + i;
            CompanionEnemy *e = &s->enemies[i];
            int maximum = 0;
            e->present = battle_slot_present(slot);
            e->picture = update_picture(i, e->present);
            if (!e->present) {
                continue;
            }
            copy_text(e->name, sizeof(e->name), battle_slot_name(slot), sizeof(e->name));
            e->hp = battle_slot_hp(slot, &maximum);
            e->hp_max = maximum;
            e->status = battle_slot_flags(slot);
            if (battle_members[slot] != NULL) {
                int k;
                for (k = 0; k < 6; k++) {
                    const int rating = battle_members[slot]->values[k];
                    e->elements[k] = (int8_t)(rating > 127 ? 127 : rating < -128 ? -128 : rating);
                }
            }
            s->enemy_count++;
        }
    }
    s->pictures = pictures_count;

    s->ship_hp = s->ship_hp_max = s->enemy_ship_hp = s->enemy_ship_hp_max = 0;
    if (s->kind == COMPANION_SHIP_BATTLE) {
        fill_ship_battle(s);
    }

    s->map = -1;
    s->map_x = s->map_y = 0.0f;
    if (s->kind == COMPANION_SKY) {
        s->map = map_position(&s->map_x, &s->map_y);
        s->map_story = script_byte_variables[6] >= 0x0E;
    }
    fill_field_map(s);

    s->deck = 0;
    if (skies_fast_forward_touch_on()) {
        s->deck |= DECK_FAST_ON;
    }
    if (skies_save_anywhere_enabled()) {
        s->deck |= DECK_SAVE_ENABLED;
        /* (not on the tick photo mode holds: its snapshot stays up until photo mode closes) */
        if (skies_save_anywhere_ready() && !skies_photo_capturing()) {
            s->deck |= DECK_SAVE_READY;
        }
    }
    if (skies_cheat_menu_encounters_on()) {
        s->deck |= DECK_ENCOUNTERS_ON;
    }
    if ((s->kind == COMPANION_FIELD || s->kind == COMPANION_SKY) && skies_save_anywhere_scene()) {
        s->deck |= DECK_SCENE;
    }
    s->fast_speed = skies_fast_forward_touch_speed();
}

/* Applies the touch buttons' commands, at the VI frame boundary like the pad's combos. */
static void run_commands(void) {
    const uint32_t head = __atomic_load_n(&commands_head, __ATOMIC_ACQUIRE);
    uint32_t tail = commands_tail;
    while (tail != head) {
        const int32_t command = commands[tail % COMMANDS];
        tail++;
        switch (command) {
        case COMMAND_FAST_TOGGLE:
            skies_fast_forward_touch(!skies_fast_forward_touch_on());
            break;
        case COMMAND_SAVE:
            skies_save_anywhere_request(skies_vi_frames());
            break;
        case COMMAND_ENCOUNTERS_TOGGLE:
            skies_cheat_menu_set_encounters(!skies_cheat_menu_encounters_on());
            break;
        default:
            break;
        }
    }
    __atomic_store_n(&commands_tail, tail, __ATOMIC_RELEASE);
}

/* Photo mode has let go of the game (src/host/vi.c): what the second screen's buttons asked while
 * it was held goes unheard, as the pad's do, or a Save tapped then would open the save menu now. */
void skies_companion_drop_commands(void) {
    __atomic_store_n(&commands_tail, __atomic_load_n(&commands_head, __ATOMIC_ACQUIRE), __ATOMIC_RELEASE);
}

#ifdef __ANDROID__
/* SkiesActivity.companionStart(): shows the presentation, if there is a display for it. */
static void start_on_android(void) {
    JNIEnv *env = (JNIEnv *)SDL_GetAndroidJNIEnv();
    jobject activity = (jobject)SDL_GetAndroidActivity();
    if (env == NULL || activity == NULL) {
        return;
    }
    jclass type = (*env)->GetObjectClass(env, activity);
    jmethodID id = (*env)->GetStaticMethodID(env, type, "companionStart", "()V");
    if (id != NULL) {
        (*env)->CallStaticVoidMethod(env, type, id);
    }
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
        skies_log(SKIES_LOG_WARNING, MODULE, "SkiesActivity.companionStart threw");
    }
    (*env)->DeleteLocalRef(env, type);
    (*env)->DeleteLocalRef(env, activity);
}
#endif

void skies_companion_frame(void) {
    SkiesCompanionSnapshot next;
    if (!enabled) {
        return;
    }
    if (!started) {
        started = 1;
#ifdef __ANDROID__
        start_on_android();
#endif
    }
    frames++;
    run_commands();
    /* Built aside, then published: seq odd while the shown copy changes. */
    memcpy(&next, &shown, sizeof(next));
    fill(&next);
    __atomic_store_n(&shown.seq, shown.seq + 1, __ATOMIC_RELAXED);
    __atomic_thread_fence(__ATOMIC_RELEASE);
    next.seq = shown.seq;
    memcpy(&shown, &next, sizeof(shown));
    __atomic_thread_fence(__ATOMIC_RELEASE);
    __atomic_store_n(&shown.seq, next.seq + 1, __ATOMIC_RELEASE);
}

/* A whole copy of the snapshot into out (size bytes); 0 if none could be taken. */
static int read_snapshot(void *out, size_t size) {
    int tries;
    if (size < sizeof(SkiesCompanionSnapshot)) {
        return 0;
    }
    for (tries = 0; tries < 64; tries++) {
        const uint32_t before = __atomic_load_n(&shown.seq, __ATOMIC_ACQUIRE);
        if (before & 1u) {
            continue;
        }
        memcpy(out, &shown, sizeof(shown));
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        if (__atomic_load_n(&shown.seq, __ATOMIC_RELAXED) == before) {
            return shown.magic == SKIES_COMPANION_MAGIC;
        }
    }
    return 0;
}

#ifdef __ANDROID__
JNIEXPORT jboolean JNICALL Java_io_github_itsendymion_skieseternal_SkiesActivity_nativeReadCompanion(JNIEnv *env,
                                                                                                    jclass type,
                                                                                                    jobject buffer) {
    void *address;
    jlong capacity;
    (void)type;
    address = (*env)->GetDirectBufferAddress(env, buffer);
    capacity = (*env)->GetDirectBufferCapacity(env, buffer);
    if (address == NULL || capacity < (jlong)sizeof(SkiesCompanionSnapshot)) {
        return JNI_FALSE;
    }
    return read_snapshot(address, (size_t)capacity) ? JNI_TRUE : JNI_FALSE;
}

/* The world map's regions, once they are read (false until then): the three planes' 28 x 24
 * cells as the disc holds them (2016 bytes, row by row), then for each of the 16 cell states
 * the save list's name of its region (28 bytes each, NUL-ended). The snapshot's map fields
 * say which plane and where the ship is. */
JNIEXPORT jboolean JNICALL Java_io_github_itsendymion_skieseternal_SkiesActivity_nativeReadCompanionMap(JNIEnv *env,
                                                                                                       jclass type,
                                                                                                       jobject buffer) {
    uint8_t *address;
    jlong capacity;
    int i;
    (void)type;
    address = (uint8_t *)(*env)->GetDirectBufferAddress(env, buffer);
    capacity = (*env)->GetDirectBufferCapacity(env, buffer);
    if (address == NULL || capacity < (jlong)(REGION_BYTES + 16 * 28) ||
        __atomic_load_n(&regions_state, __ATOMIC_ACQUIRE) != 2) {
        return JNI_FALSE;
    }
    memcpy(address, regions, REGION_BYTES); /* written once, before regions_state became 2 */
    for (i = 0; i < 16; i++) {
        const char *name = save_place_names[region_codes[i]]; /* the executable's constant table */
        char *out = (char *)address + REGION_BYTES + i * 28;
        out[0] = 0;
        if (name != NULL) {
            copy_text(out, 28, name, 28);
        }
    }
    return JNI_TRUE;
}

/* A touch button's command (COMMAND_*), queued for the game thread; false when the queue is full. */
JNIEXPORT jboolean JNICALL Java_io_github_itsendymion_skieseternal_SkiesActivity_nativeCompanionCommand(JNIEnv *env,
                                                                                                      jclass type,
                                                                                                      jint command) {
    const uint32_t head = __atomic_load_n(&commands_head, __ATOMIC_RELAXED);
    (void)env;
    (void)type;
    if (!enabled || head - __atomic_load_n(&commands_tail, __ATOMIC_ACQUIRE) >= COMMANDS) {
        return JNI_FALSE;
    }
    commands[head % COMMANDS] = command;
    __atomic_store_n(&commands_head, head + 1, __ATOMIC_RELEASE);
    return JNI_TRUE;
}

/* The field map's two layers (fill_field_map): four words (the count they belong to, the
 * snapshot's field_map; width; height; 0), then the bottom layer and the map, width x height
 * ARGB words each, row by row. False when there is no map yet or the buffer is too small. */
JNIEXPORT jboolean JNICALL Java_io_github_itsendymion_skieseternal_SkiesActivity_nativeReadCompanionFieldMap(
    JNIEnv *env, jclass type, jobject buffer) {
    uint32_t *address;
    jlong capacity;
    int tries;
    (void)type;
    address = (uint32_t *)(*env)->GetDirectBufferAddress(env, buffer);
    capacity = (*env)->GetDirectBufferCapacity(env, buffer);
    if (address == NULL) {
        return JNI_FALSE;
    }
    for (tries = 0; tries < 64; tries++) {
        const uint32_t before = __atomic_load_n(&field_map_seq, __ATOMIC_ACQUIRE);
        const uint32_t w = (uint32_t)field_layer_w, h = (uint32_t)field_layer_h, count = field_map_count;
        if (before & 1u) {
            continue;
        }
        if (count == 0 || w == 0 || h == 0 || capacity < (jlong)(4 + 2 * w * h) * 4) {
            return JNI_FALSE;
        }
        memcpy(address + 4, field_layers[0], (size_t)w * h * 4);
        memcpy(address + 4 + w * h, field_layers[1], (size_t)w * h * 4);
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        if (__atomic_load_n(&field_map_seq, __ATOMIC_RELAXED) == before) {
            address[0] = count;
            address[1] = w;
            address[2] = h;
            address[3] = 0;
            return JNI_TRUE;
        }
    }
    return JNI_FALSE;
}

/* The enemies' name pictures: 8 of PICTURE_W x PICTURE_H ARGB words, in slot order, and the
 * count they belong to (the snapshot's `pictures`) as a ninth block's first word. */
JNIEXPORT jboolean JNICALL Java_io_github_itsendymion_skieseternal_SkiesActivity_nativeReadCompanionPictures(
    JNIEnv *env, jclass type, jobject buffer) {
    uint8_t *address;
    jlong capacity;
    int tries;
    (void)type;
    address = (uint8_t *)(*env)->GetDirectBufferAddress(env, buffer);
    capacity = (*env)->GetDirectBufferCapacity(env, buffer);
    if (address == NULL || capacity < (jlong)(sizeof(pictures) + sizeof(uint32_t))) {
        return JNI_FALSE;
    }
    for (tries = 0; tries < 64; tries++) {
        const uint32_t before = __atomic_load_n(&pictures_seq, __ATOMIC_ACQUIRE);
        uint32_t count;
        if (before & 1u) {
            continue;
        }
        memcpy(address, pictures, sizeof(pictures));
        count = pictures_count;
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        if (__atomic_load_n(&pictures_seq, __ATOMIC_RELAXED) == before) {
            memcpy(address + sizeof(pictures), &count, sizeof(count));
            return JNI_TRUE;
        }
    }
    return JNI_FALSE;
}
#endif
