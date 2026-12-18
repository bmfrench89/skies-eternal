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
 * as text; nativeReadCompanionPictures), and the bottom screen's touch buttons, whose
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
#include "../scripting/scripting.h"

#include <SDL3/SDL_thread.h>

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
#define SKIES_COMPANION_VERSION 6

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
} SkiesCompanionSnapshot;  /* 576 */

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
_Static_assert(sizeof(SkiesCompanionSnapshot) == 576, "the snapshot is 576 bytes");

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
extern char *const lbl_802B9428[];       /* the save list's place names, by save location */
#define COMPANION_SAVE_PLACES 75         /* lbl_802B9428's entries (config/retail_data.json) */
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

/* The names mods give the routes they add (a `place: <route> <name>` line of a mod's
 * mod.txt; docs/modding/disc-mods.md), read once; a later mod's wins. */
#define MOD_PLACES_MAX 16
static struct {
    int route;
    char name[28];
} mod_places[MOD_PLACES_MAX];
static int mod_place_count = -1;

static void load_mod_places(void) {
    static char mods[SKIES_SCRIPT_MODS_MAX][64];
    const char *folder = skies_scripts_folder();
    int count, i;
    mod_place_count = 0;
    if (folder == NULL) {
        return;
    }
    count = skies_script_mods(folder, mods, SKIES_SCRIPT_MODS_MAX);
    for (i = 0; i < count; i++) {
        char path[1300], line[160];
        FILE *file;
        snprintf(path, sizeof(path), "%s/mods/%s/mod.txt", folder, mods[i]);
        file = fopen(path, "r");
        if (file == NULL) {
            continue;
        }
        while (fgets(line, sizeof(line), file) != NULL && mod_place_count < MOD_PLACES_MAX) {
            int route, at = 0;
            if (sscanf(line, "place: %d %n", &route, &at) == 1 && at > 0 && line[at] != 0) {
                mod_places[mod_place_count].route = route;
                copy_text(mod_places[mod_place_count].name, sizeof(mod_places[0].name), line + at, strlen(line + at));
                mod_place_count++;
            }
        }
        fclose(file);
    }
}

static const char *mod_place(int route) {
    if (mod_place_count < 0) {
        load_mod_places();
    }
    for (int i = mod_place_count - 1; i >= 0; i--) {
        if (mod_places[i].route == route && mod_places[i].name[0] != 0) {
            return mod_places[i].name;
        }
    }
    return NULL;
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
        const char *added = mod_place(route);
        const int location = added != NULL ? -1
                             : place_location(route == WORLD_MAP_ROUTE ? WORLD_MAP_LOCATION : script_byte_variables[0x2C]);
        s->place[0] = 0;
        if (added != NULL) {
            /* A route a mod adds keeps the name the mod gives it: the scene's save
             * location is still the room's the player came from. */
            copy_text(s->place, sizeof(s->place), added, sizeof(s->place));
        } else if (location >= 0 && location < COMPANION_SAVE_PLACES &&
            lbl_802B9428[location] != NULL) {
            copy_text(s->place, sizeof(s->place), lbl_802B9428[location], sizeof(s->place));
        }
        if (s->place[0] == 0) {
            find_place(s->place, sizeof(s->place), route, s->letter);
        }
    } else if (s->kind != COMPANION_BATTLE) { /* a battle keeps the place it was fought in */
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

    s->deck = 0;
    if (skies_fast_forward_touch_on()) {
        s->deck |= DECK_FAST_ON;
    }
    if (skies_save_anywhere_enabled()) {
        s->deck |= DECK_SAVE_ENABLED;
        if (skies_save_anywhere_ready()) {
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
        const char *name = lbl_802B9428[region_codes[i]]; /* the executable's constant table */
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
