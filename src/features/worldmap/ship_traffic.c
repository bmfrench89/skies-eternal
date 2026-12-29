/*
 * Ship traffic on the world map (--ship-traffic, the development notes): ships that sail
 * lanes between ports. A port feature with no console counterpart, off by default; with it off
 * nothing here runs and nothing is allocated.
 *
 * Where the ships are is src/traffic's business (skies_traffic.h): it follows from a clock, which
 * is all this keeps. The clock counts the ticks the world map runs for, so a battle on deck leaves
 * the ships where they were. When play time has gone elsewhere (a stay in town, another save
 * loaded) the clock is set by it, so the same save always finds the same ships.
 *
 * One task under the player's ship draws them. It ends with that ship, or as the field is torn
 * down. Each ship is drawn as the game draws its own other ships (guarded_ship_route_task,
 * fldManshipE): an actor record filled in as spawned_task_init_object does, the far plane at 1200,
 * and route_object_draw_with_textures. One record serves every ship in turn. The game's own ships
 * are left alone: nothing is added to its list of 64 (manship_record_load), and its random numbers
 * are not drawn from.
 *
 * Looks only: a ship can't be touched or hailed. One in the way climbs over the player's.
 */

#include "../../host/platform.h"
#include "../../game/include/field_actor.h"
#include "../../game/include/task.h"
#include "skies_traffic.h"

#include <dolphin/dvd.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::ship_traffic"

enum {
    TICKS_A_SECOND = 30,
    CLOCK_SLACK = 20 * TICKS_A_SECOND, /* how far the clock may drift from play time */
    WORLD_MAP = 0x63,
    MODE_FIELD = 6,
    FIELD_RUNS = 8, /* field_mode_machine's states */
    FIELD_ENDS = 11,
    TASK_ENDS = 0x40, /* SkiesTask flags */
    MOST_SHIPS = 128, /* drawn in a tick, nearest first: `busy` has up to 57 in range, by Sailors' Island, and more
                       * with the weather's longer sight */
    HIDE_TICKS = 20,  /* to fade out as a script takes the player or a flag its ships, and back */
    MOST_FLAGS = 8,   /* that lanes name; any more hide their ships at once */
};
#define FAR_PLANE 1200.0f /* the game's own for ships */
#define CLEARANCE 14.0f   /* a ship this near the player's climbs over it, from this far off: */
#define CLEAR_WITHIN 70.0f

extern int32_t main_mode;
extern int32_t main_mode_states[]; /* one a mode */
extern unsigned char party_route[]; /* +4 the map's number (a word) */
extern FieldActor *player_actor;   /* on the world map, the ship */
extern int32_t player_ship_placed;
extern int32_t player_script_held;
extern int32_t play_time_seconds;
extern uint32_t event_flag_bits[]; /* read here, never written */
extern float view_near, fog_near, fog_far;

extern SkiesTask *task_create_payload_after_parent(SkiesTask *parent, void *callback, int32_t size);
extern void route_motion_record_init(FieldActor *actor);
extern void *arena_allocate_tracked(int32_t size);
extern void *arena_resize_any_list(void *block, uint32_t size);
extern int32_t texture_cache_register_archive_texture(int32_t index, void *file);
extern void model_load_relocate_mld(void *file);
extern void fn_80250850(void); /* resets the GX texture caches */
extern void *field_record_model_textures(void **textures, void *record, int32_t index);
extern int32_t texture_cache_register_list(void *list);
extern void clip_planes_push(void *task);
extern void clip_planes_pop(void);
extern void view_set_near_far(float near, float far);
extern float skies_weather_far(float far); /* src/features/worldmap/weather.cpp: farther with --weather */
extern void route_object_draw_with_textures(FieldActor *actor);
extern float (*matrix_stack_top)[4]; /* the matrix stack's top: the view, between two draws */

/* A map file as model_load_relocate_mld leaves it, and one of its records. */
typedef struct {
    int32_t count;
    GuestPtr records;
} MapFile;
typedef struct {
    uint32_t id, key;
    unsigned char pad_08[8];
    GuestPtr parameters; /* a count, then as many words */
    GuestPtr models;
    GuestPtr ground;
    GuestPtr motions; /* a count, then as many addresses */
    unsigned char pad_20[0x24];
    float place[9]; /* position, turn, scale */
} MapRecord;
_Static_assert(sizeof(MapRecord) == 0x68, "a map file's records are 0x68 bytes");

/* What each kind of ship can be drawn as: records of map files, by their keys. A file is loaded
 * when the first ship that needs it comes in sight. The files are the fewest that give each kind
 * two looks: two event files with ships in them, the world map's own base file and a few of its
 * cells. Every record's scale is 1, as that of the map's own ship of the same model. The ships
 * that hunt (tv905000, tv905500, tv907300) and those of characters are left out. */
static const struct {
    uint32_t kind;
    const char *path;
    uint32_t key;
} looks[] = {
    {SKIES_TRAFFIC_TRADER, "/field/a243ac03.mld", 4294936760u},     /* tv900100, with a balloon */
    {SKIES_TRAFFIC_TRADER, "/field/a243ac03.mld", 4294936770u},     /* tv900200, one sail */
    {SKIES_TRAFFIC_TRADER, "/field/a243ac03.mld", 4294936780u},     /* tv902000, two masts */
    {SKIES_TRAFFIC_VALUAN, "/field/a099aa.mld", 3017},              /* tv902900, a tank barge */
    {SKIES_TRAFFIC_VALUAN, "/field/fiel53a.mld", 3014},             /* tv901400, with a lamp */
    {SKIES_TRAFFIC_NASR, "/field/fiel33a.mld", 3013},               /* tv900500 */
    {SKIES_TRAFFIC_NASR, "/field/fiel44a.mld", 3012},               /* tv900600 */
    {SKIES_TRAFFIC_NASR_GUARD, "/field/fiel44a.mld", 3007},         /* tv908300 */
    {SKIES_TRAFFIC_NASR_GUARD, "/field/fiel44a.mld", 3006},         /* tv908400 */
    {SKIES_TRAFFIC_IXATAKA, "/field/fiel31a.mld", 3018},            /* tv900700 */
    {SKIES_TRAFFIC_IXATAKA, "/field/fiel31a.mld", 3020},            /* tv902400 */
    {SKIES_TRAFFIC_YAFUTOMA, "/field/a299a17.mld", 1702},           /* tv901100 */
    {SKIES_TRAFFIC_YAFUTOMA, "/field/a299a17.mld", 1703},           /* tv901200 */
    {SKIES_TRAFFIC_YAFUTOMA, "/field/a299a17.mld", 1704},           /* tv902600 */
    {SKIES_TRAFFIC_YAFUTOMA, "/field/a299a17.mld", 1705},           /* tv902700 */
};
enum { LOOKS = sizeof(looks) / sizeof(looks[0]) };

typedef struct {
    int tried;
    MapFile *file;
    FieldActor actor; /* as the record would spawn */
    float frames;     /* of its motion; 0 without one */
} Look;

static int enabled;
static int log_ships;           /* SKIES_SHIP_TRAFFIC=log */
/* As the game's own ships are: the player's is meant to look big beside them (Endymion, 2026-12-24).
 * SKIES_SHIP_TRAFFIC=scale=N tries another size. */
#define SHIP_SCALE 1.0f
static float ship_scale = SHIP_SCALE;

#include "../savestate/kept_begin.h"
static double traffic_clock = -1; /* ticks */
static SkiesTask *traffic_task;
static Look traffic_looks[LOOKS]; /* of this field: their files go with it */
static int traffic_hidden;        /* 0 in sight, HIDE_TICKS out of it */
static struct {
    uint32_t flag;
    int hidden; /* ticks it has been set, up to HIDE_TICKS */
} traffic_flags[MOST_FLAGS];      /* those that hide lanes */
static int traffic_flag_count;
#include "../savestate/kept_end.h"

static char *read_text(const char *path, uint32_t *length) {
    FILE *file = fopen(path, "rb");
    char *text = NULL;
    long size;
    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) == 0 && (size = ftell(file)) >= 0 && fseek(file, 0, SEEK_SET) == 0 &&
        (text = malloc((size_t)size + 1)) != NULL) {
        *length = (uint32_t)fread(text, 1, (size_t)size, file);
    }
    fclose(file);
    return text;
}

int skies_ship_traffic_configure(const char *amount) {
    static const struct {
        const char *name;
        float density;
    } amounts[] = {{"light", 1.0f}, {"normal", 2.0f}, {"busy", 3.0f}};
    const char *settings = getenv("SKIES_SHIP_TRAFFIC");
    const char *lanes = settings != NULL ? strstr(settings, "lanes=") : NULL;
    char error[200] = "";
    char *text = NULL;
    uint32_t length = 0;
    float density = 0;
    int ships;

    for (size_t i = 0; i < sizeof(amounts) / sizeof(amounts[0]); i++) {
        if (strcmp(amount != NULL ? amount : "normal", amounts[i].name) == 0) {
            density = amounts[i].density;
        }
    }
    if (density == 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--ship-traffic takes light, normal or busy, not \"%s\"", amount);
        return 0;
    }
    log_ships = settings != NULL && strncmp(settings, "log", 3) == 0;
    if (settings != NULL && strstr(settings, "scale=") != NULL) {
        ship_scale = strtof(strstr(settings, "scale=") + 6, NULL);
        ship_scale = ship_scale >= 0.5f && ship_scale <= 4.0f ? ship_scale : SHIP_SCALE;
    }
    if (lanes != NULL) { /* the rest of the setting is a lane file to try */
        text = read_text(lanes + 6, &length);
        if (text == NULL) {
            skies_log(SKIES_LOG_ERROR, MODULE, "cannot read %s", lanes + 6);
            return 0;
        }
    }
    ships = skies_traffic_load(text, length, density, error, sizeof(error));
    free(text);
    if (ships < 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "the lanes: %s", error);
        return 0;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "%d ships on their lanes", ships);
    traffic_clock = -1; /* set by play time again: it stood still while the option was off */
    enabled = 1;
    return 1;
}

/* In the game: the task stays with its models until the field ends, and draws nothing. */
void skies_ship_traffic_off(void) { enabled = 0; }

/* A map file and its textures, as model_load_with_textures leaves it. The game's own load asks its
 * modelled disc drive, and each question moves the clock of a --fast run on: the next ship
 * battle, which seeds the random numbers from the clock, then played another way. */
static MapFile *load_file(const char *path) {
    enum { TEXTURES = 0x10, TEXTURE_RECORD = 0x2C }; /* the header's word for the table's offset */
    int entry = DVDConvertPathToEntrynum(path);
    size_t size = 0;
    unsigned char *data = entry >= 0 ? skies_disc_read_whole(entry, &size) : NULL;
    unsigned char *file = data != NULL ? arena_allocate_tracked((int32_t)((size + 31) & ~(size_t)31)) : NULL;
    int32_t index = 0;

    if (file != NULL) {
        uint32_t table;
        memcpy(file, data, size);
        fn_80250850();
        while (texture_cache_register_archive_texture(index, file) != 0) {
            index++;
        }
        table = *(uint32_t *)(file + TEXTURES);
        /* The pictures after the table are in the texture cache now. */
        file = arena_resize_any_list(file, table + 4 + *(uint32_t *)(file + table) * TEXTURE_RECORD);
        model_load_relocate_mld(file);
    }
    free(data);
    return (MapFile *)file;
}

/* The map file at `path`: another look's copy, or loaded now. */
static MapFile *file_of(const char *path) {
    for (int i = 0; i < LOOKS; i++) {
        if (traffic_looks[i].file != NULL && strcmp(looks[i].path, path) == 0) {
            return traffic_looks[i].file;
        }
    }
    return load_file(path);
}

static void hide_volume(GuestPtr model);

/* The actor record `ship` is drawn with, or NULL when it has no model. */
static Look *look_of(const SkiesTrafficShip *ship) {
    Look *look;
    MapRecord *record = NULL;
    void *textures = NULL;
    int choices[LOOKS], count = 0, index;

    for (int i = 0; i < LOOKS; i++) {
        if (looks[i].kind == ship->kind) {
            choices[count++] = i;
        }
    }
    if (count == 0) {
        return NULL;
    }
    index = choices[ship->vessel % (uint32_t)count];
    look = &traffic_looks[index];
    if (look->tried) {
        return look->actor.model_E4 != 0 ? look : NULL;
    }
    look->tried = 1;
    look->file = file_of(looks[index].path);
    for (int32_t i = 0; look->file != NULL && i < look->file->count; i++) {
        MapRecord *each = (MapRecord *)HOST(look->file->records) + i;
        if (each->key == looks[index].key) {
            record = each;
        }
    }
    if (record == NULL) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s has no object %u", looks[index].path, looks[index].key);
        return NULL;
    }
    route_motion_record_init(&look->actor);
    {
        const uint32_t *parameters = HOST(record->parameters);
        const uint32_t *motions = HOST(record->motions);
        look->actor.draw = parameters != NULL && parameters[0] > 5 ? (unsigned short)parameters[6] : 0;
        for (uint32_t i = 1; motions != NULL && i <= motions[0]; i++) { /* the first may be empty */
            if (motions[i] != 0) {
                look->actor.current_E8 = motions[i];
                look->frames = (float)((const uint32_t *)HOST(motions[i]))[1];
                break;
            }
        }
    }
    look->actor.model_E4 = GUEST(field_record_model_textures(&textures, record, 0));
    look->actor.resource_100 = GUEST(textures);
    look->actor.input = GUEST(record);
    look->actor.speed = -1100.0f; /* as the game's ships have it */
    look->actor.weight = -FAR_PLANE;
    look->actor.enabled = 1;
    look->actor.render_value_2C = 1;
    if (look->actor.model_E4 != 0) {
        hide_volume(look->actor.model_E4);
    }
    if (textures != NULL) {
        texture_cache_register_list(textures);
    }
    return look->actor.model_E4 != 0 ? look : NULL;
}

/* Hides the box a ship's collision volume is made from. It is a part of the model, below its
 * root; collision_list_build_attach hides it the same way when the game spawns a ship, by the
 * flag on the root's children, which leaves their own children (the ship) to be drawn. */
static void hide_volume(GuestPtr model) {
    enum { ROOT = 8, CHILD = 0x2C, NEXT = 0x30, HIDDEN = 8 }; /* a model's root; a node's words */
    unsigned char *node = (unsigned char *)HOST(model) + ROOT;
    uint32_t link = *(uint32_t *)(node + CHILD);
    while (link != 0) {
        node = HOST(link);
        *(uint32_t *)node |= HIDDEN;
        link = *(uint32_t *)(node + NEXT);
    }
}

/* How far a ship `distance` away and `above` the player's (below 0: under it) climbs to clear it. */
static float climb(float distance, float above) {
    float near = 1.0f - distance / CLEAR_WITHIN;
    float level = 1.0f - fabsf(above) / (2.0f * CLEARANCE);
    if (near <= 0 || level <= 0) {
        return 0;
    }
    return CLEARANCE * near * near * (3.0f - 2.0f * near) * level;
}

static void draw_ship(const SkiesTrafficShip *ship, float shown) {
    Look *look = look_of(ship);
    FieldActor *actor;
    float dx = ship->x - player_actor->position.x;
    float dz = ship->z - player_actor->position.z;

    if (look == NULL) {
        return;
    }
    actor = &look->actor;
    actor->position.x = ship->x;
    actor->position.y = ship->y + climb(sqrtf(dx * dx + dz * dz), ship->y - player_actor->position.y);
    actor->position.z = ship->z;
    actor->angle_x = (unsigned int)ship->pitch;
    actor->angle = ship->heading;
    actor->angle_z = (unsigned int)ship->bank;
    actor->scale.x = actor->scale.y = actor->scale.z = ship_scale; /* every record's own is 1 */
    shown *= ship->presence;
    {
        const float *view = matrix_stack_top[2];
        const float away = -(view[0] * actor->position.x + view[1] * actor->position.y + view[2] * actor->position.z + view[3]);
        actor->fade = skies_real_clouds_veil(shown, away) ? 0.0f : shown - 1.0f; /* 0 is solid */
    }
    if (look->frames > 1.0f) {
        actor->frame = (float)fmod(traffic_clock + 17.0 * ship->part, look->frames - 1.0f);
        actor->step_190 = 0; /* the clock steps it */
    }
    skies_frame_rate_part(ship->part);
    route_object_draw_with_textures(actor);
    skies_real_clouds_veil(1.0f, 0.0f);
}

static void set_clock(void) {
    double played = (double)play_time_seconds * TICKS_A_SECOND;
    if (traffic_clock < 0 || fabs(traffic_clock - played) > CLOCK_SLACK) {
        traffic_clock = played;
    }
}

/* How long each flag that hides a lane has been set, up to HIDE_TICKS: its ships fade.
 *
 * Every ship of the game's own has an event flag, and is gone while it is set (guarded_ship_route_task,
 * ship_routes.c). The world map script sets and clears them as the map starts, by the story's phase
 * (murahune in me099a to me099q, all alike):
 *   until 0x7A, 0xC8 and 0xCD     sets 1496 to 1498 (0x5D8 to 0x5DA): no Ixa'takan ships
 *   0xCD set, 0xDE clear          clears 1496 and 1497, sets 1498
 *   0xDE set                      clears 1498
 *   0x13C set, and ever after     sets 1481 and 1483 (0x5C9, 0x5CB): the Nasr Air Guard is gone
 * A lane goes by the flag of a ship like its own (hidden-by=). */
static int flag_set(uint32_t flag) { return (event_flag_bits[flag >> 5] & (1u << (flag & 31))) != 0; }

static float flag_hides(uint32_t flag) {
    int i = 0;
    while (i < traffic_flag_count && traffic_flags[i].flag != flag) {
        i++;
    }
    if (i == MOST_FLAGS) {
        return flag_set(flag) ? 1.0f : 0.0f;
    }
    if (i == traffic_flag_count) { /* first asked about: as it is, without a fade */
        traffic_flags[i].flag = flag;
        traffic_flags[i].hidden = flag_set(flag) ? HIDE_TICKS : 0;
        traffic_flag_count++;
    }
    return (float)traffic_flags[i].hidden / HIDE_TICKS;
}

static void follow_flags(void) {
    for (int i = 0; i < traffic_flag_count; i++) {
        int *hidden = &traffic_flags[i].hidden;
        if (flag_set(traffic_flags[i].flag)) {
            *hidden += *hidden < HIDE_TICKS;
        } else {
            *hidden -= *hidden > 0;
        }
    }
}

static void traffic_task_run(SkiesTask *task) {
    SkiesTrafficShip ships[MOST_SHIPS];
    uint32_t count;
    float shown;

    if (task != traffic_task || (task->parent->flags & TASK_ENDS) != 0 || main_mode_states[MODE_FIELD] == FIELD_ENDS) {
        if (task == traffic_task) {
            traffic_task = NULL;
        }
        task->flags |= TASK_ENDS;
        return;
    }
    if (!enabled || player_actor == NULL || player_ship_placed == 0) {
        return;
    }
    if (traffic_clock < 0) {
        set_clock();
    }
    traffic_clock += 1;
    follow_flags();
    if (player_script_held == 1) {
        traffic_hidden += traffic_hidden < HIDE_TICKS;
    } else {
        traffic_hidden -= traffic_hidden > 0;
    }
    shown = 1.0f - (float)traffic_hidden / HIDE_TICKS;
    if (shown <= 0) {
        return;
    }
    count = skies_traffic_near(traffic_clock, flag_hides, &player_actor->position.x, -skies_weather_far(-FAR_PLANE), ships, MOST_SHIPS);

    clip_planes_push(task);
    fog_near = view_near;
    fog_far = -FAR_PLANE;
    view_set_near_far(view_near, -FAR_PLANE);
    for (uint32_t i = 0; i < count; i++) {
        draw_ship(&ships[i], shown);
    }
    skies_frame_rate_part(0);
    clip_planes_pop();

    if (log_ships && (long long)traffic_clock % (10 * TICKS_A_SECOND) == 0) {
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: %u ships in sight", skies_vi_frames(), count);
        for (uint32_t i = 0; i < count; i++) {
            skies_log(SKIES_LOG_INFO, MODULE, "  %u kind %u at %.0f %.0f %.0f heading %d", ships[i].part, ships[i].kind,
                      ships[i].x, ships[i].y, ships[i].z, ships[i].heading);
        }
    }
}

void skies_ship_traffic_frame(void) {
    SkiesTask *ship;

    if (!enabled && traffic_task == NULL) {
        return;
    }
    if (skies_task_list_freed || main_mode != MODE_FIELD || *(int32_t *)(party_route + 4) != WORLD_MAP) {
        traffic_task = NULL; /* it went with the field */
        return;
    }
    if (!enabled || traffic_task != NULL || main_mode_states[MODE_FIELD] != FIELD_RUNS || player_actor == NULL ||
        player_ship_placed == 0) {
        return;
    }
    ship = (SkiesTask *)((unsigned char *)player_actor - SKIES_TASK_HEADER);
    if (ship->slots[0] != player_actor || (ship->flags & TASK_ENDS) != 0) {
        return;
    }
    traffic_task = task_create_payload_after_parent(ship, (void *)traffic_task_run, 4);
    memset(traffic_looks, 0, sizeof(traffic_looks));
    traffic_flag_count = 0;
    traffic_hidden = player_script_held == 1 ? HIDE_TICKS : 0;
    set_clock();
}
