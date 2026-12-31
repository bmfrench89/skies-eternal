/*
 * Far land on the world map (with --weather, docs/weather.md): the islands of the cells the game
 * has not loaded, so that land comes out of the haze a long way off and never close by.
 *
 * The game keeps the ship's cell of 2,400 units and its eight neighbours (map_cell_loader_task,
 * src/game/field/map_cells.c), so there is land to at least 2,400 units and no farther. This
 * loads the cell files of the ring round those (16 more), hands their cloud walls to the real clouds
 * (cloud_walls.cpp) and draws only their islands, each as
 * its own task would (map_cell_follower_delayed): the same model at the same place by the same
 * calls. It spawns none of the game's objects, so nothing there moves, sounds, collides or draws
 * from the game's random numbers. While the game loads a cell the ship comes near, the copy here
 * stays until the game's own is drawn.
 *
 * One task under the player's ship does it, as in ship_traffic.c, and the files are loaded and kept
 * as they are there: they go with the field. Without --weather nothing here runs.
 */

#include "../../host/platform.h"
#include "../../game/include/field_actor.h"
#include "../../game/include/heap.h"
#include "../../game/include/look_hooks.h"
#include "../../game/include/task.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::far_land"

enum {
    ROWS = 6,
    COLUMNS = 7,
    REACH = 2,       /* cells either way of the ship's */
    WORLD_MAP = 0x63,
    MODE_FIELD = 6,
    FIELD_RUNS = 8,  /* field_mode_machine's states */
    FIELD_ENDS = 11,
    TASK_ENDS = 0x40, /* SkiesTask flags */
    CELL_RUNS = 6,   /* map_cell_loader_task's state while it runs a cell's objects ... */
    CELL_SHOWS = 4,  /* ... which draw from their second tick on; and two to spare */
    CELL_LINGERS = 8, /* ticks a cell's file is kept once out of reach: pictures between ticks still read it */
    LOAD_EVERY = 6,  /* ticks from one file to the next once the first ring is there */
    TEXTURES = 0x400, /* the texture cache's places (texture_cache_records) ... */
    TEXTURES_LEFT = 192, /* ... and those this leaves the game */
    HEAP_LEFT = 8 * 1024 * 1024, /* bytes of the heap left in one piece */
};
#define CELL_SIZE 2400.0f
#define WORLD_HALF_X 8400.0f
#define WORLD_HALF_Z 7200.0f

extern int32_t DVDConvertPathToEntrynum(const char *path); /* dolphin/dvd.h, whose types heap.h has too */

extern int main_mode;
extern int32_t main_mode_states[]; /* one a mode */
extern unsigned char party_route[]; /* +0x04: the route's mode word (99: the world map) */
extern FieldActor *player_actor;   /* on the world map, the ship */
extern int32_t player_ship_placed;
extern float view_near, fog_near, fog_far;
extern int32_t heap_current_index;
extern uint32_t render_texture_live_count;
extern char world_cell_file_names[ROWS][COLUMNS][0x10]; /* fiel<row><column><version> */
extern SkiesTask *map_cell_tasks[];                     /* map_cell_loader_task's, a row after another */

extern SkiesTask *task_create_payload_after_parent(SkiesTask *parent, void *callback, int32_t size);
extern void route_motion_record_init(FieldActor *actor);
extern void *arena_allocate_tracked(int32_t size);
extern void *arena_resize_any_list(void *block, uint32_t size);
extern void arena_free_list0_clone(void *block);
extern int32_t texture_cache_register_archive_texture(int32_t index, void *file);
extern int32_t texture_cache_release_archive(void *file, int32_t force);
extern int32_t texture_cache_register_list(void *list);
extern int32_t texture_cache_release_list(void *list, int32_t force);
extern void model_load_relocate_mld(void *file);
extern void fn_80250850(void); /* resets the GX texture caches */
extern void *field_record_model_textures(void **textures, void *record, int32_t index);
extern uint32_t model_chunk_find_name(signed char *name);
extern void *model_chunk_skip_known_header(void *model);
extern void clip_planes_push(void *task);
extern void clip_planes_pop(void);
extern void view_set_near_far(float near, float far);
extern void deferred_set_alpha_threshold(int threshold);
extern void deferred_reset_alpha_threshold(void);
extern void route_object_draw_with_textures(FieldActor *actor);
extern void route_object_draw_plain_wrapped(FieldActor *actor);
extern uint32_t event_flag_bits[];
extern int valua_sky_sheet(int type);         /* map_cells.c: one of Valua's dark sheets ... */
extern int skies_weather_valua(void);          /* ... which are left out while the weather's storm stands there */
extern void skies_weather_see(void);           /* weather.cpp: moves the sight on */
extern float skies_weather_land(void); /* weather.cpp: how far off land is to be seen; 0 without far land */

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
    unsigned char pad_20[4];
    char name[0x20];  /* its kind */
    float place[9];   /* position, turn (degrees), scale */
} MapRecord;
_Static_assert(sizeof(MapRecord) == 0x68, "a map file's records are 0x68 bytes");

typedef struct {
    MapFile *file;
    FieldActor *islands; /* `count` of them, in the game's heap as the file is */
    int count;
    int unloadable; /* its file would not load: not asked for again */
    int away;       /* ticks out of reach */
    int shown;      /* ticks the game has run the cell's own objects */
} Cell;

#include "../savestate/kept_begin.h"
static SkiesTask *far_task;
static Cell far_cells[ROWS][COLUMNS];
static int far_wait;  /* ticks until another file may load */
static int far_whole; /* the ring was whole once */
#include "../savestate/kept_end.h"

/* The heap's largest free piece, as a model's file needs. */
HEAP_UNSANITIZED static int32_t largest_piece(void) {
    int32_t largest = 0;
    for (const HeapCell *cell = heap_descriptors[heap_current_index].free; cell != NULL; cell = cell->next) {
        largest = cell->size > largest ? cell->size : largest;
    }
    return largest;
}

/* A cell's file with its textures, as model_load_with_textures leaves it, read past the game's
 * modelled disc drive for the reason load_file in ship_traffic.c gives. NULL when there is no room. */
static MapFile *load_file(const char *path, int *unloadable) {
    enum { TABLE = 0x10, TEXTURE_RECORD = 0x2C }; /* the header's word for the texture table's offset */
    int entry = DVDConvertPathToEntrynum(path);
    size_t size = 0;
    unsigned char *data = entry >= 0 ? skies_disc_read_whole(entry, &size) : NULL;
    unsigned char *file = NULL;
    int32_t index = 0;
    uint32_t table;

    *unloadable = data == NULL;
    if (data != NULL && (int64_t)largest_piece() - (int64_t)size > HEAP_LEFT) {
        file = arena_allocate_tracked((int32_t)((size + 31) & ~(size_t)31));
    }
    if (file != NULL) {
        memcpy(file, data, size);
        fn_80250850();
        while (texture_cache_register_archive_texture(index, file) != 0) {
            index++;
        }
        table = *(uint32_t *)(file + TABLE);
        /* The pictures after the table are in the texture cache now. */
        file = arena_resize_any_list(file, table + 4 + *(uint32_t *)(file + table) * TEXTURE_RECORD);
        model_load_relocate_mld(file);
    }
    free(data);
    return (MapFile *)file;
}

/* The kinds of record that are land: fldIsland and fldbaseIsland. */
static int is_land(const MapRecord *record) {
    return strncmp(record->name, "fldIsland", sizeof(record->name)) == 0 ||
           strncmp(record->name, "fldbaseIsland", sizeof(record->name)) == 0;
}

/* Hides the box a collision volume is made from, as collision_list_build_attach does for the
 * objects the game spawns whose kind has one. */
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

/* An island as its record would spawn (spawned_task_init_object, then state 0 of
 * map_cell_follower_delayed), its place kept in the cell's own frame (`target`). */
static void make_island(FieldActor *island, MapRecord *record, int row, int column) {
    const float turn = 182.04445f; /* the game's units a degree */
    const uint32_t *parameters = HOST(record->parameters);
    const uint32_t *motions = HOST(record->motions);
    const uint32_t count = parameters != NULL ? parameters[0] : 0;
    void *textures = NULL;
    uint32_t volume;

    memset(island, 0, sizeof(*island));
    route_motion_record_init(island);
    island->input = GUEST(record);
    island->id_17A = (unsigned short)record->key;
    island->target.x = record->place[0] - (WORLD_HALF_X - CELL_SIZE * (float)column - 0.5f * CELL_SIZE);
    island->target.y = record->place[1];
    island->target.z = record->place[2] - (WORLD_HALF_Z - CELL_SIZE * (float)row - 0.5f * CELL_SIZE);
    island->angle_x = (unsigned int)(int)(turn * record->place[3]);
    island->angle = (int)(turn * record->place[4]);
    island->angle_z = (unsigned int)(int)(turn * record->place[5]);
    island->scale.x = record->place[6];
    island->scale.y = record->place[7];
    island->scale.z = record->place[8];
    island->draw = count > 5 ? (unsigned short)parameters[6] : 0;
    if ((island->draw & 0xFF) >= 9) { /* spawns hidden */
        island->mode = 0;
        island->draw -= 9;
    }
    island->phase_16E = count > 7 ? (short)parameters[8] : 0;
    island->model_E4 = GUEST(field_record_model_textures(&textures, record, 0));
    island->resource_100 = GUEST(textures);
    if (motions != NULL && motions[0] != 0 && motions[1] != 0) {
        island->current_E8 = motions[1];
        island->secondary_EC = motions[0] > 1 ? motions[2] : 0;
    } else {
        island->secondary_EC = motions != NULL && motions[0] > 0 ? motions[1] : 0;
    }
    volume = model_chunk_find_name((signed char *)record->name);
    if (island->model_E4 != 0 && volume != 0xFFFFFFFFu && (volume >> 16) != 0) {
        hide_volume(island->model_E4);
    }
    if (textures != NULL) {
        texture_cache_register_list(textures);
    }
    island->enabled = 1;
    island->render_value_2C = 1;
    /* The state 0 of map_cell_follower_delayed: its record's fifth parameter's bit 0x10. */
    if (count > 4 && (parameters[5] & 0x10) != 0) {
        island->draw &= (unsigned short)~0x1000;
    } else {
        island->draw |= 0x1000;
    }
    island->draw |= 0x2000;
}

static void release_cell(Cell *cell) {
    for (int i = 0; i < cell->count; i++) {
        if (cell->islands[i].resource_100 != 0) {
            texture_cache_release_list(HOST(cell->islands[i].resource_100), 0);
        }
    }
    if (cell->islands != NULL) {
        arena_free_list0_clone(cell->islands);
    }
    if (cell->file != NULL) {
        texture_cache_release_archive(cell->file, 0);
        arena_free_list0_clone(cell->file);
    }
    memset(cell, 0, sizeof(*cell));
}

/* Loads a cell's file and its islands. Returns 0 when there is no room for it now. */
static int load_cell(Cell *cell, int row, int column) {
    char path[0x40]; /* the names end in .mld */
    MapRecord *records;
    int count = 0;

    if (render_texture_live_count + TEXTURES_LEFT > TEXTURES) {
        return 0;
    }
    snprintf(path, sizeof(path), "/field/%.15s", world_cell_file_names[row][column]);
    cell->file = load_file(path, &cell->unloadable);
    if (cell->file == NULL) {
        if (cell->unloadable) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s would not load", path);
        }
        return cell->unloadable;
    }
    records = (MapRecord *)HOST(cell->file->records);
    for (int32_t i = 0; i < cell->file->count; i++) {
        count += is_land(&records[i]);
    }
    if (count != 0) {
        cell->islands = arena_allocate_tracked((int32_t)(count * sizeof(FieldActor)));
        for (int32_t i = 0; i < cell->file->count; i++) {
            if (is_land(&records[i])) {
                make_island(&cell->islands[cell->count++], &records[i], row, column);
            }
        }
    }
    skies_log(SKIES_LOG_DEBUG, MODULE, "%s: %d islands; %u textures live, %d KB of heap in one piece", path, count,
              render_texture_live_count, largest_piece() / 1024);
    return 1;
}

/* How many cells `cell` is from `from`, the short way round a map of `size`. */
static int steps(int cell, int from, int size) {
    int away = ((cell - from) % size + size) % size;
    return away > size / 2 ? away - size : away;
}

/* Whether no part of the cell with its middle at (x, z) can be seen from the ship with land drawn to a depth of `land`: that is
 * half as far again at the sides of a wide picture, and an island may reach past its cell's edge. */
static int out_of_sight(float x, float z, float land) {
    const float reach = 1.5f * land + 600.0f;
    const float aside = fabsf(x - player_actor->position.x) - 0.5f * CELL_SIZE;
    const float ahead = fabsf(z - player_actor->position.z) - 0.5f * CELL_SIZE;
    return aside > reach || ahead > reach;
}

static int ring_of(int dx, int dz) { return abs(dx) > abs(dz) ? abs(dx) : abs(dz); }

static void draw_cell(Cell *cell, float x, float z) {
    for (int i = 0; i < cell->count; i++) {
        FieldActor *island = &cell->islands[i];
        if (island->model_E4 == 0 || (valua_sky_sheet(island->id_17A) && skies_weather_valua())) {
            continue;
        }
        island->position.x = island->target.x + x;
        island->position.y = island->target.y;
        island->position.z = island->target.z + z;
        if (island->current_E8 == 0) {
            route_object_draw_plain_wrapped(island);
        } else {
            route_object_draw_with_textures(island);
        }
    }
}

/* Hands over a cell's cloud walls as their own task does each tick (fld_storm1_wall_task), (x, z) being where the cell's middle is
 * from the ship and `ship_cell` the middle of the ship's. The walls of a cell are spawned without conditions; which there are goes by the file's version. */
static void show_walls(const Cell *cell, int row, int column, float x, float z, const float *ship_cell) {
    MapRecord *records = HOST(cell->file->records);
    const float own_x = WORLD_HALF_X - CELL_SIZE * ((float)column + 0.5f);
    const float own_z = WORLD_HALF_Z - CELL_SIZE * ((float)row + 0.5f);

    for (int32_t i = 0; skies_cloud_walls_on == 1 && i < cell->file->count; i++) {
        if (strncmp(records[i].name, "fldStorm1", sizeof(records[i].name)) == 0) {
            void *textures = NULL;
            const float place[3] = {records[i].place[0] - own_x + x, records[i].place[1],
                                    records[i].place[2] - own_z + z};
            void *model = field_record_model_textures(&textures, &records[i], 0);

            if (model != NULL) {
                skies_cloud_wall(model_chunk_skip_known_header(model), place, ship_cell);
            }
        }
    }
}

static void far_land_run(SkiesTask *task) {
    const float land = skies_weather_land();
    int ship_row, ship_column, missing = 0;
    int next_row = -1, next_column = 0, next_rank = 0;

    if (task != far_task || (task->parent->flags & TASK_ENDS) != 0 || main_mode_states[MODE_FIELD] == FIELD_ENDS) {
        if (task == far_task) {
            far_task = NULL;
        }
        task->flags |= TASK_ENDS;
        return;
    }
    if (player_actor == NULL || player_ship_placed == 0) {
        return;
    }
    ship_column = (int)((WORLD_HALF_X - player_actor->position.x) / CELL_SIZE);
    ship_row = (int)((WORLD_HALF_Z - player_actor->position.z) / CELL_SIZE);

    if (land > 0.0f) {
        clip_planes_push(task);
        fog_near = view_near;
        fog_far = -land;
        view_set_near_far(view_near, -land);
        deferred_set_alpha_threshold(0xC0);
    }
    for (int row = 0; row < ROWS; row++) {
        for (int column = 0; column < COLUMNS; column++) {
            Cell *cell = &far_cells[row][column];
            const int dx = steps(column, ship_column, COLUMNS), dz = steps(row, ship_row, ROWS);
            const int ring = ring_of(dx, dz);
            const SkiesTask *game = map_cell_tasks[row * COLUMNS + column];
            const int runs = ring <= 1 && game != NULL && game->state == CELL_RUNS;

            cell->shown = runs ? cell->shown + (cell->shown < CELL_SHOWS) : 0;
            if (ring > REACH || land <= 0.0f) {
                if (cell->file != NULL && ++cell->away > CELL_LINGERS) {
                    release_cell(cell);
                }
                continue;
            }
            cell->away = 0;
            if (cell->file == NULL) {
                /* The ring first, what lies ahead or beside before what the game has of its own. */
                if (!cell->unloadable && (next_row < 0 || ring > next_rank)) {
                    next_row = row;
                    next_column = column;
                    next_rank = ring;
                }
                missing += ring == REACH; /* with a hole in it one must not see that far */
            } else if (cell->shown < CELL_SHOWS) {
                const float x = WORLD_HALF_X - CELL_SIZE * (float)(ship_column + dx) - 0.5f * CELL_SIZE;
                const float z = WORLD_HALF_Z - CELL_SIZE * (float)(ship_row + dz) - 0.5f * CELL_SIZE;

                const float ship_cell[3] = {WORLD_HALF_X - CELL_SIZE * ((float)ship_column + 0.5f), 0.0f,
                                            WORLD_HALF_Z - CELL_SIZE * ((float)ship_row + 0.5f)};

                show_walls(cell, row, column, x, z, ship_cell);
                if (!out_of_sight(x, z, land)) {
                    draw_cell(cell, x, z);
                }
            }
        }
    }
    if (land > 0.0f) {
        deferred_reset_alpha_threshold();
        clip_planes_pop();
    }
    far_whole |= missing == 0;
    far_wait -= far_wait > 0;
    if (next_row >= 0 && far_wait == 0) {
        /* The first ring comes a file a tick, behind the map's fade; later ones are spread out. */
        far_wait = load_cell(&far_cells[next_row][next_column], next_row, next_column) ? (far_whole ? LOAD_EVERY : 1) : 60;
    }
}

/*
 * skies_far_land_there (port; from weather.cpp).
 * Out: 1 while the ring of cells round the game's own has its land: one can see past the game's cells.
 */
int skies_far_land_there(void) { return far_task != NULL && far_whole; }

/*
 * skies_far_land_twisters (port; from weather.cpp, once a tick).
 * Game: none. The ten tornadoes on the way to Ixa'taka are fldGeneral objects of two cells' files, 5100 to 5109, in some
 *   versions of the map only; the 5110s and 5120s are the skirts and wisps round them.
 * Out: at[k], x and z of object 5100 + k on the map, and 1 in there[k] while its cell is loaded and its event is on.
 * Side effects: none.
 * Confirmed: where they stand, in the plain game (Mac, 2026-12-26); this reading of them not yet.
 */
void skies_far_land_twisters(float at[10][2], int there[10]) {
    memset(there, 0, 10 * sizeof(there[0]));
    if (far_task == NULL) {
        return;
    }
    for (int cell = 0; cell < ROWS * COLUMNS; cell++) {
        const MapFile *file = far_cells[cell / COLUMNS][cell % COLUMNS].file;
        const MapRecord *records = file != NULL ? HOST(file->records) : NULL;

        for (int32_t i = 0; file != NULL && i < file->count; i++) {
            const uint32_t key = records[i].key;

            if (key >= 5100 && key < 5110) {
                const uint32_t *parameters = HOST(records[i].parameters);
                const int32_t event = parameters != NULL && parameters[0] >= 15 ? (int32_t)parameters[15] : -1;

                at[key - 5100][0] = records[i].place[0];
                at[key - 5100][1] = records[i].place[2];
                there[key - 5100] = event == -1 || (event_flag_bits[(uint32_t)event >> 5] >> (event & 0x1F) & 1) != 0;
            }
        }
    }
}

/* Whether cells beyond the game's are being loaded or are there (texture_cache.c). */
int skies_far_land_running(void) { return far_task != NULL; }

/* Starts the task on the world map (vi.c, once a frame). */
void skies_far_land_frame(void) {
    SkiesTask *ship;

    skies_weather_see();
    if (far_task == NULL && skies_weather_land() <= 0.0f) {
        return;
    }
    if (skies_task_list_freed || main_mode != MODE_FIELD || *(int32_t *)(party_route + 4) != WORLD_MAP) {
        far_task = NULL; /* it went with the field, and so did the files */
        return;
    }
    if (far_task != NULL || main_mode_states[MODE_FIELD] != FIELD_RUNS || player_actor == NULL ||
        player_ship_placed == 0) {
        return;
    }
    ship = (SkiesTask *)((unsigned char *)player_actor - SKIES_TASK_HEADER);
    if (ship->slots[0] != player_actor || (ship->flags & TASK_ENDS) != 0) {
        return;
    }
    memset(far_cells, 0, sizeof(far_cells));
    far_wait = 0;
    far_whole = 0;
    far_task = task_create_payload_after_parent(ship, (void *)far_land_run, 4);
}
