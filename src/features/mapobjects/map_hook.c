/*
 * --map-objects <dir>: fields play the object lists in <dir>/retail/maps (what
 * --extract-maps wrote, edited by the player) in place of the disc's (docs/map-objects.md,
 * decision 0026).
 *
 * A map file names the disc section it came from by fingerprint, not by path, so the
 * loader needs no file names: when a model file is relocated (model_load_relocate_mld),
 * skies_map_objects_capture fingerprints its section while it is still in disc byte
 * order, and when a file with that fingerprint differs from the disc it keeps the pair.
 * When the field publishes the file (field_data_publish_read, field_data_publish_memory,
 * field_data_load_sync), before anything walks its records, skies_map_objects_publish
 * builds the edited records and their lists in a block of their own, in the host form
 * the relocation leaves (guest addresses, host order, command headers as host halfwords:
 * map_objects.h), and points the file's header at them. field_data_teardown hands the
 * block back (skies_map_objects_release) once the file is gone.
 *
 * What an edit can change: every word of every record and list, the number of objects,
 * the texture names. What it reuses: the model, ground and motion chunks the file
 * already prepared when it was relocated (registered, or bound with their POF0 stream):
 * an item must be one the disc's objects name in the same list, which --verify-maps
 * checks (skies_map_objects_check_edit). Model files the field does not publish (battle,
 * title, menus) keep the disc's objects.
 */

#include "../savestate/save_state.h"
#include "platform.h"
#include "../../formats/map_objects.h"
#include "map_files.h"
#include "map_lua.h"
#include "scripting.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::maps"

extern void *arena_allocate_tracked(int size);
extern void arena_free_list0_clone(void *allocation);
void skies_model_file_relocated(void *file);

static char folder_path[1100];
static int configured;
static SkiesMapFolder folder;

/* Files fingerprinted at relocation, waiting to be published. */
#define CAPTURES 16
typedef struct Capture {
    void *file;
    SkiesMapFile *edit;
    SkiesMapObjects disc;
} Capture;
static Capture captures[CAPTURES];
static unsigned capture_next;

/* Files playing an edit, and the block holding its records. */
#define APPLIED 64
typedef struct Applied {
    void *file;
    void *table;
} Applied;
static Applied applied[APPLIED];

static void report(int level, const char *message) {
    SkiesLogLevel levels[] = {SKIES_LOG_INFO, SKIES_LOG_WARNING, SKIES_LOG_ERROR};
    skies_log(levels[level < 0 || level > 2 ? 2 : level], MODULE, "%s", message);
}

void skies_map_objects_configure(const char *dir) {
    snprintf(folder_path, sizeof(folder_path), "%s/retail/maps", dir);
    configured = 1;
}

int skies_map_objects_load(void) {
    lua_State *L;
    if (!configured) {
        return 1;
    }
    skies_script_set_reporter(report);
    L = skies_script_open(NULL);
    if (L == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "Lua could not start");
        return 0;
    }
    skies_map_lua_install(L);
    skies_map_folder_load(L, folder_path, &folder);
    skies_script_close(L);
    if (folder.errors > 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%d map files in %s do not read (above)", folder.errors, folder_path);
        return 0;
    }
    if (folder.count == 0) {
        skies_log(SKIES_LOG_ERROR, MODULE,
                  "no map files in %s: run the game once with --extract-maps to extract them from your disc",
                  folder_path);
        return 0;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "--map-objects: %d map files from %s", folder.count, folder_path);
    return 1;
}

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

static void drop_capture(Capture *capture) {
    skies_map_objects_free(&capture->disc);
    memset(capture, 0, sizeof(*capture));
}

/*
 * skies_map_objects_capture: notes a model file whose object list a map file edits.
 *
 * Game: model_load_relocate_mld calls it for every model file it relocates, first thing,
 *   while the file is still in disc byte order.
 * In: file, the loaded file; length, its block size (0 when unknown).
 * Out: nothing.
 * Side effects: with --map-objects, forgets any earlier capture of the same address (so a
 *   stale one is never published), and when the file has an "NMLD" section whose
 *   fingerprint names a map file that differs from it, keeps the file with that map file
 *   and the disc's objects for skies_map_objects_publish. Without --map-objects, nothing.
 * Confirmed: unit tests (tests/mapobjects) for the reading and fingerprint; in the game on
 *   the Mac (docs/map-objects.md).
 */
void skies_map_objects_capture(void *file, unsigned int length) {
    const uint8_t *data = file;
    SkiesMapObjects disc;
    SkiesMapFile *edit;
    char error[256];
    int edited, others;
    uint64_t source;

    if (folder.count == 0 || file == NULL) {
        return;
    }
    for (unsigned i = 0; i < CAPTURES; i++) {
        if (captures[i].file == file) {
            drop_capture(&captures[i]);
        }
    }
    if (memcmp(data + 0x14, "NMLD", 4) != 0) {
        return;
    }
    if (length == 0) {
        length = be32(data + 0xC); /* the end of the lists, from the header itself */
    }
    source = skies_map_objects_fingerprint(data, length);
    if (source == 0) {
        return;
    }
    for (int i = 0;; i++) {
        if (i == folder.count) {
            return; /* no map file from this section */
        }
        if (folder.files[i].source == source) {
            /* Names the map file a field loads, for finding the one to edit. */
            skies_log(SKIES_LOG_DEBUG, MODULE, "%s: loaded", folder.files[i].relative);
            break;
        }
    }
    if (!skies_map_objects_read(data, length, &disc, error, sizeof(error))) {
        return;
    }
    edit = skies_map_folder_pick(&folder, source, &disc, &edited, &others);
    if (!edited) {
        skies_map_objects_free(&disc);
        return;
    }
    if (!skies_map_objects_check_edit(&disc, &edit->objects, error, sizeof(error))) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: not played: %s", edit->relative, error);
        skies_map_objects_free(&disc);
        return;
    }
    if (others > 0) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%d other edited map files come from the same section; %s plays", others,
                  edit->relative);
    }
    drop_capture(&captures[capture_next]);
    captures[capture_next] = (Capture){file, edit, disc};
    capture_next = (capture_next + 1) % CAPTURES;
}

/* --------------------------------------------------------------------------- */
/* Building the records */

static void put32(uint8_t *at, uint32_t value) { memcpy(at, &value, 4); }
static uint32_t get32(const uint8_t *at) {
    uint32_t value;
    memcpy(&value, at, 4);
    return value;
}

static size_t list_size(const SkiesMapList *list) { return list->present ? 4 + 4 * (size_t)list->count : 0; }

static size_t texture_size(const SkiesMapObject *object) {
    return object->has_textures ? 8 + (12 + SKIES_MAP_NAME_SIZE) * (size_t)object->texture_count : 0;
}

/* The relocated item for `item` in list `list`: the word the relocation left in the same
 * place of a disc record that names it. */
static uint32_t relocated_item(const Capture *c, const uint8_t *records, int list, uint32_t item) {
    if (item == 0) {
        return 0;
    }
    for (uint32_t i = 0; i < c->disc.count; i++) {
        const SkiesMapList *l = &c->disc.objects[i].lists[list];
        for (uint32_t j = 0; j < l->count; j++) {
            if (l->items[j] == item) {
                const uint8_t *items = skies_host_address(get32(records + i * SKIES_MAP_RECORD_SIZE + 8 + 4 * list));
                return get32(items + 4 + 4 * j);
            }
        }
    }
    return 0; /* skies_map_objects_check_edit made sure it is not reached */
}

/* A disc record's relocated texture list with the same names, or 0. */
static uint32_t same_textures(const Capture *c, const uint8_t *records, const SkiesMapObject *object) {
    for (uint32_t i = 0; i < c->disc.count; i++) {
        const SkiesMapObject *d = &c->disc.objects[i];
        if (d->has_textures && d->texture_count == object->texture_count &&
            memcmp(d->textures, object->textures, (size_t)d->texture_count * SKIES_MAP_NAME_SIZE) == 0) {
            return get32(records + i * SKIES_MAP_RECORD_SIZE + 0x20);
        }
    }
    return 0;
}

static uint32_t write_list(uint8_t **cursor, const SkiesMapList *list, int which, const Capture *c,
                           const uint8_t *records) {
    uint8_t *at = *cursor;
    if (!list->present) {
        return 0;
    }
    put32(at, list->count);
    if (which == SKIES_MAP_PARAMS) {
        uint32_t *words = malloc(4 * (size_t)list->count + 4);
        skies_map_params_host_words(list, words);
        memcpy(at + 4, words, 4 * (size_t)list->count);
        free(words);
    } else {
        for (uint32_t j = 0; j < list->count; j++) {
            uint32_t item = list->items[j];
            put32(at + 4 + 4 * j, which >= SKIES_MAP_MODELS ? relocated_item(c, records, which, item) : item);
        }
    }
    *cursor = at + 4 + 4 * (size_t)list->count;
    return skies_guest_address(at);
}

static uint32_t write_textures(uint8_t **cursor, const SkiesMapObject *object, const Capture *c,
                               const uint8_t *records) {
    uint32_t reused;
    uint8_t *table = *cursor, *entries = table + 8, *names = entries + 12 * (size_t)object->texture_count;
    if (!object->has_textures) {
        return 0;
    }
    reused = same_textures(c, records, object);
    if (reused != 0) {
        return reused;
    }
    /* As model_file_relocate_texture_list leaves one: {entries, count}, entries {name, 0, 0}. */
    put32(table, object->texture_count ? skies_guest_address(entries) : 0);
    put32(table + 4, object->texture_count);
    for (uint32_t k = 0; k < object->texture_count; k++) {
        memcpy(names + k * SKIES_MAP_NAME_SIZE, object->textures[k], SKIES_MAP_NAME_SIZE);
        put32(entries + 12 * k, skies_guest_address(names + k * SKIES_MAP_NAME_SIZE));
        put32(entries + 12 * k + 4, 0);
        put32(entries + 12 * k + 8, 0);
    }
    *cursor = names + SKIES_MAP_NAME_SIZE * (size_t)object->texture_count;
    return skies_guest_address(table);
}

static void release_applied(Applied *entry) {
    arena_free_list0_clone(entry->table);
    entry->file = NULL;
    entry->table = NULL;
}

/*
 * skies_map_objects_publish: points a field file at its edited object list.
 *
 * Game: the field's publish paths (field_data_publish_read, field_data_publish_memory,
 *   field_data_load_sync) call it when a relocated field file is about to be published,
 *   before ground_links_wire, field_data_spawn_objects and light_area_mark_file walk its
 *   records; so do the streaming loaders when they take a file from a background load
 *   (route_loader_machine, a house's room; map_cell_loader_task, a map cell), before
 *   their spawns.
 * In: file, the relocated model file.
 * Out: nothing.
 * Side effects: when skies_map_objects_capture kept the file, allocates a tracked-arena
 *   block, writes the map file's records and lists into it as the relocation would have
 *   left them (ids, keys and parameters in host order with command headers as host
 *   halfwords, list offsets as guest addresses, model, ground and motion items as the
 *   relocated words of the disc record that names the same chunk, a texture list reused
 *   from a disc record with the same names or written fresh), stores the count and the
 *   records' guest address in the file's header and records the header again
 *   (skies_model_file_relocated). Otherwise nothing.
 * Confirmed: in the game on the Mac with an edited map (docs/map-objects.md): the Lower City
 *   inn's room a005ba, streamed by route_loader_machine, with an NPC and the save point moved
 *   and objects added (2026-11-18).
 */
void skies_map_objects_publish(void *file) {
    Capture *c = NULL;
    const SkiesMapObjects *edit;
    const uint8_t *records;
    uint8_t *table, *cursor;
    size_t size;
    unsigned slot;

    if (file == NULL) {
        return;
    }
    for (unsigned i = 0; i < CAPTURES; i++) {
        if (captures[i].file == file) {
            c = &captures[i];
        }
    }
    if (c == NULL) {
        return;
    }
    for (slot = 0; slot < APPLIED; slot++) {
        if (applied[slot].file == file) {
            release_applied(&applied[slot]); /* a block left by a file freed elsewhere */
        }
    }
    edit = &c->edit->objects;
    records = skies_host_address(get32((uint8_t *)file + 4));
    if (get32(file) != c->disc.count || records == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: the loaded file does not hold the disc's %u records; not played",
                  c->edit->relative, c->disc.count);
        drop_capture(c);
        return;
    }
    size = (size_t)edit->count * SKIES_MAP_RECORD_SIZE;
    for (uint32_t i = 0; i < edit->count; i++) {
        for (int l = 0; l < SKIES_MAP_LISTS; l++) {
            size += list_size(&edit->objects[i].lists[l]);
        }
        size += texture_size(&edit->objects[i]);
    }
    table = arena_allocate_tracked((int)(size ? size : 4));
    if (table == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: no room for its %u objects; the disc's play", c->edit->relative,
                  edit->count);
        drop_capture(c);
        return;
    }
    cursor = table + (size_t)edit->count * SKIES_MAP_RECORD_SIZE;
    for (uint32_t i = 0; i < edit->count; i++) {
        const SkiesMapObject *object = &edit->objects[i];
        uint8_t *record = table + (size_t)i * SKIES_MAP_RECORD_SIZE;
        memset(record, 0, SKIES_MAP_RECORD_SIZE);
        put32(record, object->id);
        put32(record + 4, object->key);
        for (int l = 0; l < SKIES_MAP_LISTS; l++) {
            put32(record + 8 + 4 * l, write_list(&cursor, &object->lists[l], l, c, records));
        }
        put32(record + 0x20, write_textures(&cursor, object, c, records));
        memcpy(record + 0x24, object->name, SKIES_MAP_NAME_SIZE);
        memcpy(record + 0x44, object->place, sizeof(object->place));
    }
    put32(file, edit->count);
    put32((uint8_t *)file + 4, skies_guest_address(table));
    skies_model_file_relocated(file);
    for (slot = 0; slot < APPLIED && applied[slot].file != NULL; slot++) {
    }
    if (slot == APPLIED) {
        slot = 0;
        skies_log(SKIES_LOG_WARNING, MODULE, "more than %d edited files at once; the oldest block is kept", APPLIED);
        applied[0].file = NULL;
    }
    applied[slot] = (Applied){file, table};
    skies_log(SKIES_LOG_INFO, MODULE, "%s plays: %u objects (%u on the disc)", c->edit->relative, edit->count,
              c->disc.count);
    drop_capture(c);
}

/*
 * skies_map_objects_release: frees the edited object list of a field file that is gone.
 *
 * Game: field_data_teardown calls it after it has freed the file, and the streaming loaders
 *   (route_loader_machine, map_cell_loader_task) after they free a file they loaded.
 * In: file, the freed file's address.
 * Out: nothing.
 * Side effects: frees the block skies_map_objects_publish made for the file, if any.
 * Confirmed: read from code; the teardown's own walks of the records (light_area_release_file,
 *   release_entries) run before the file is freed, while the block still holds them.
 */
void skies_map_objects_release(void *file) {
    for (unsigned slot = 0; slot < APPLIED; slot++) {
        if (applied[slot].file == file && file != NULL) {
            release_applied(&applied[slot]);
        }
    }
}

/* Save states (src/features/savestate): the files in the game's memory that play an edit. A file read but
 * not yet published when the state was saved plays the disc's objects. */
void skies_state_map_objects(SkiesState *state) {
    SKIES_STATE_VALUE(state, applied);
    if (skies_state_loading(state)) {
        for (int i = 0; i < CAPTURES; i++) {
            drop_capture(&captures[i]);
        }
        capture_next = 0;
    }
}
