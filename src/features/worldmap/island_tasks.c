/*
 * The mods' islands on the world map (docs/modding/islands.md).
 *
 * The disc's world map is 7 by 6 cells of 2,400 units, each a model file of the same kind
 * as a room's, which map_cell_loader_task (map_cells.c) loads when the ship comes near and
 * lets go when it has left. An island of a mod is one more of these: a model file with a
 * task that does as that one does, in the cell it stands in, and with the same functions:
 *
 *   - map_cell_spawn_batch makes an actor of each record, by its kind. A `fldIsland` is
 *     drawn by map_cell_follower_delayed, with the map's fog, light and far plane, and is
 *     kept in its place as the map wraps round. A `fldName` is a place to land:
 *     world_cell_marker_task, with its label and the A button (route_markers.c, which asks
 *     mod_islands.h for the label and the reach of a landing of a mod's).
 *   - map_cell_run_objects runs them each frame.
 *
 * What an island has that a cell has not:
 *
 *   - Its place. The records of a cell's file say where on the map they are; an island's are
 *     about its own middle, and the task turns and moves them. An island that hangs from a
 *     landing of the disc's (`near`) waits for the cell that landing is in, whose file has
 *     its place, so no mod has to know where on the disc's map anything is.
 *   - What is solid. Which kinds of object are solid is in a table of the game's program
 *     (collision_list_build_attach), which has no row for a kind of ours. The task makes
 *     the volumes of a `fldSolid` record itself, with the mask that keeps the ship out
 *     (field_ship_push_out_volumes, field_ship_may_hold).
 *
 * Without a mod that has an islands.lua none of this does anything.
 */

#include "island_tasks.h"

#include "mod_islands.h"
#include "platform.h"

#include "../../game/include/field_actor.h"
#include "../../game/include/guest.h"
#include "../../game/include/task.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define MODULE "skies::islands"

#define CELL 2400.0f /* a cell's side; the map is 7 of them wide and 6 deep, about its middle */
#define HALF_X 8400.0f
#define HALF_Z 7200.0f
#define ANGLE_UNITS (65536.0f / 360.0f)
#define SOLID_MASK 0x4800 /* what the ship is kept out of (field_ship_push_out_volumes) */

/* A record of a model file, relocated (map_objects.h has it whole). */
typedef struct Record {
    uint32_t id, key;
    GuestPtr parameters, models, grounds, motions, textures_18, links, textures;
    char kind[0x20];
    float position[3], turn[3], scale[3];
} Record;
_Static_assert(offsetof(Record, kind) == 0x24, "a record's kind is at +0x24");
_Static_assert(offsetof(Record, position) == 0x44, "a record's place is at +0x44");
_Static_assert(sizeof(Record) == 0x68, "a record has 0x68 bytes");

typedef struct ModelFile {
    uint32_t count;
    GuestPtr records;
} ModelFile;

/* What a cell's loader keeps at its slot 0 (map_cells.c, MapCellLoaderTaskPayload), which
 * map_cell_spawn_batch and map_cell_run_objects read; the island's own words follow. */
typedef struct Work {
    uint8_t previous, pad_01[3];
    int32_t column, pad_08, row;
    GuestPtr file, loading, tasks;
    int32_t stopping; /* +0x1C: the actors watch it, and end when it is 1 */
    int32_t next;
    int index;     /* which island */
    int placed;    /* 1: x and z are known */
    float x, z;    /* its middle on the map */
    int missing;   /* its file could not be found, which has been said */
    int settled;   /* its actors have had their first frame, which leaves them beside their place */
} Work;
_Static_assert(offsetof(Work, column) == 0x04 && offsetof(Work, row) == 0x0C && offsetof(Work, file) == 0x10 &&
                   offsetof(Work, tasks) == 0x18 && offsetof(Work, stopping) == 0x1C && offsetof(Work, next) == 0x20,
               "a cell's payload");

typedef struct CellStep {
    int32_t x, y, z;
} CellStep;

/* A model file's model: a header of 8 bytes, then the root of its tree. */
typedef struct VolumeList {
    GuestPtr callback, owner;
    uint32_t key;
    uint8_t pad_0C[4];
    uint16_t mask, id;
    uint8_t pad_14[4];
    GuestPtr position, scale, turn;
} VolumeList;
_Static_assert(offsetof(VolumeList, mask) == 0x10 && offsetof(VolumeList, position) == 0x18,
               "a volume list's header");

extern FieldActor *player_actor;
extern int player_ship_placed;
extern int world_cell_object_count;

extern SkiesTask *task_create_after_parent(SkiesTask *parent, void *callback);
extern int task_release(void *task);
extern void *arena_allocate_counted_flagged_list0(int count, unsigned int size);
extern void arena_free_list0_clone(void *block);
extern int file_exists_on_disc(const char *path);
extern void *model_load_with_textures(char *name);
extern void *model_load_start_background(void *task, char *name);
extern int model_load_background_flag(void);
extern int model_load_background_status(void *load);
extern void *model_load_take_background(void *load);
extern void texture_cache_release_archive(void *file, int force);
extern void field_data_register_mode1(int mode, void *file, void *name);
extern void field_data_drop_node(void *file);
extern int map_cell_offset_classify(void *position, CellStep *cell);
extern int map_cell_spawn_batch(void *task, unsigned int count);
extern int map_cell_run_objects(void *work, int queue);
extern void *collision_list_from_tree(void *root);
extern void collision_list_update_world(void *list);
extern void collision_sorted_node_insert(void *list);

enum { WAITING, LOADING, UP, GOING };

static SkiesTask *tasks[SKIES_MOD_ISLANDS_MAX];
static int task_count;
static int map_shown; /* the map's first cells are up, and it is on the screen */

static const Record *records_of(const ModelFile *file) { return HOST(file->records); }

/* The same place on the map, within its bounds: it wraps round both ways. */
static float within(float at, float half) {
    while (at < -half) {
        at += 2.0f * half;
    }
    while (at >= half) {
        at -= 2.0f * half;
    }
    return at;
}

static void place(Work *work, const SkiesModIsland *island, float x, float z) {
    work->x = within(x, HALF_X);
    work->z = within(z, HALF_Z);
    work->column = (int32_t)((HALF_X - work->x) / CELL);
    work->row = (int32_t)((HALF_Z - work->z) / CELL);
    /* A place on the last edge itself is in the last cell. */
    work->column = work->column > 6 ? 6 : work->column;
    work->row = work->row > 5 ? 5 : work->row;
    work->placed = 1;
    skies_log(SKIES_LOG_INFO, MODULE, "%s: at %.0f, %.0f, height %.0f", island->file, work->x, work->z, island->height);
}

/* Whether the ship is in the island's cell or one beside it, when the disc's would be up. */
static int is_near(const Work *work) {
    CellStep step = {work->column, 0, work->row};
    return (char)map_cell_offset_classify(&player_actor->position, &step) != 'N';
}

static void path_of(char *path, size_t size, const SkiesModIsland *island) {
    snprintf(path, size, "/field/%s", island->file);
}

/* The volume of a solid thing, kept where the actor is. */
static void make_solid(FieldActor *actor, const Record *record) {
    VolumeList *list;
    if (actor->model_E4 == 0) {
        return;
    }
    list = collision_list_from_tree((uint8_t *)HOST(actor->model_E4) + 8);
    actor->model_E4 = 0; /* what is solid is not seen: map_cell_follower_delayed draws nothing without one */
    if (list == NULL) {
        return;
    }
    list->owner = GUEST(actor);
    list->key = record->key;
    list->mask = SOLID_MASK;
    list->id = 0xFFFF; /* no ladder, rope or bar (ship_special_volume_types) */
    list->position = GUEST(&actor->position);
    list->scale = GUEST(&actor->scale);
    list->turn = GUEST(&actor->angle_x);
    actor->resource = GUEST(list); /* route_task_release takes it off the game's list and frees it */
    collision_list_update_world(list);
    collision_sorted_node_insert(list);
}

/* The file is loaded: its actors, each at its place on the map. */
static void bring_up(SkiesTask *task, Work *work, const SkiesModIsland *island, ModelFile *file) {
    float turn = island->turn * (3.14159265f / 180.0f), sine = sinf(turn), cosine = cosf(turn);
    uint8_t *actors = arena_allocate_counted_flagged_list0((int)file->count, SKIES_CELL_TASK_SIZE);
    memset(actors, 0, (size_t)file->count * SKIES_CELL_TASK_SIZE);
    work->file = GUEST(file);
    work->tasks = GUEST(actors);
    work->stopping = 0;
    work->next = 0;
    map_cell_spawn_batch(task, file->count);
    for (uint32_t i = 0; i < file->count; i++) {
        const Record *record = &records_of(file)[i];
        FieldActor *actor = SKIES_TASK_PAYLOAD(actors + (size_t)i * SKIES_CELL_TASK_SIZE);
        float x = record->position[0], z = record->position[2];
        actor->position.x = work->x + cosine * x + sine * z;
        actor->position.y = island->height + record->position[1];
        actor->position.z = work->z - sine * x + cosine * z;
        actor->angle += (int)(island->turn * ANGLE_UNITS);
        if (strncmp(record->kind, "fldSolid", sizeof(record->kind)) == 0) {
            make_solid(actor, record);
        }
    }
    field_data_register_mode1(0x7FFF, file, (void *)island->file);
    work->settled = 0;
    task->state = UP;
}

/* The solid things go with their actors, which the map's wrap moves. */
static void move_solids(const Work *work) {
    const ModelFile *file = HOST(work->file);
    uint8_t *actors = HOST(work->tasks);
    for (uint32_t i = 0; i < file->count; i++) {
        const FieldActor *actor = SKIES_TASK_PAYLOAD(actors + (size_t)i * SKIES_CELL_TASK_SIZE);
        if (actor->resource != 0 && strncmp(records_of(file)[i].kind, "fldSolid", 0x20) == 0) {
            collision_list_update_world(HOST(actor->resource));
        }
    }
}

static void island_task(SkiesTask *task) {
    Work *work = TASK_SLOT0(task);
    const SkiesModIsland *island = skies_mod_island(work->index);
    char path[64];

    if (island == NULL || player_actor == NULL || !player_ship_placed || !work->placed) {
        return;
    }
    path_of(path, sizeof(path), island);
    switch (task->state) {
    case WAITING:
        if (work->missing || !is_near(work)) {
            break;
        }
        if (!file_exists_on_disc(path)) {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s: no such file, so its island is not there", path);
            work->missing = 1;
        } else if (!map_shown) {
            bring_up(task, work, island, model_load_with_textures(path));
        } else if (model_load_background_flag() == 0) { /* one at a time, as the cells do */
            work->loading = GUEST(model_load_start_background(task, path));
            task->state = LOADING;
        }
        break;
    case LOADING:
        if (model_load_background_status(HOST(work->loading)) == 1) {
            ModelFile *file = model_load_take_background(HOST(work->loading));
            work->loading = 0;
            bring_up(task, work, island, file);
        }
        break;
    case UP:
        if (is_near(work)) {
            map_cell_run_objects(work, 1);
            if (work->settled) {
                move_solids(work);
            }
            work->settled = 1;
        } else {
            work->stopping = 1;
            while (map_cell_run_objects(work, 0) != 0) {
            }
            task->state = GOING; /* the file goes a frame later: this one may still draw from it */
        }
        break;
    case GOING: {
        ModelFile *file = HOST(work->file);
        field_data_drop_node(file);
        world_cell_object_count -= (int)file->count;
        arena_free_list0_clone(HOST(work->tasks));
        texture_cache_release_archive(file, 0);
        arena_free_list0_clone(file);
        work->tasks = work->file = 0;
        task->state = WAITING;
        break;
    }
    }
}

void skies_islands_begin(void *grid) {
    task_count = 0;
    map_shown = 0;
    for (int i = 0; i < skies_mod_island_count(); i++) {
        const SkiesModIsland *island = skies_mod_island(i);
        SkiesTask *task = task_create_after_parent(grid, island_task);
        Work *work = arena_allocate_counted_flagged_list0(1, sizeof(Work));
        memset(work, 0, sizeof(*work));
        work->index = i;
        TASK_SLOT0(task) = work;
        if (island->near == 0) {
            place(work, island, island->x, island->z);
        }
        tasks[task_count++] = task;
    }
}

void skies_islands_cell_loaded(void *cell) {
    const ModelFile *file = cell;
    if (task_count == 0 || file == NULL) {
        return;
    }
    for (uint32_t r = 0; r < file->count; r++) {
        const Record *record = &records_of(file)[r];
        if (strncmp(record->kind, "fldName", sizeof(record->kind)) != 0) {
            continue;
        }
        for (int i = 0; i < task_count; i++) {
            Work *work = TASK_SLOT0(tasks[i]);
            const SkiesModIsland *island = skies_mod_island(work->index);
            if (!work->placed && island != NULL && island->near == (int)record->key) {
                place(work, island, record->position[0] + island->x, record->position[2] + island->z);
            }
        }
    }
}

int skies_islands_ready(void) {
    for (int i = 0; i < task_count && !map_shown; i++) {
        const Work *work = TASK_SLOT0(tasks[i]);
        if (work->placed && !work->missing && tasks[i]->state != UP && player_actor != NULL && is_near(work)) {
            return 0;
        }
    }
    map_shown = 1;
    return 1;
}

void skies_islands_end(void) {
    for (int i = 0; i < task_count; i++) {
        task_release(tasks[i]);
    }
    task_count = 0;
}
