/*
 * mod_coverage_check: on the player's own disc, that a mod can reach everything the game
 * reads from the enemy files (docs/modding/coverage.md). Run by hand, never by checks.sh:
 * it needs the disc. Nothing it reads may be committed, and it writes nothing.
 *
 *     cmake --build --preset units-only --target mod_coverage_check
 *     build/units-only/mod_coverage_check <extracted disc>/files [--scripts <scripts folder>] [-v]
 *         --scripts <dir>  also read the .lua files under <dir>/retail/events (the converted field scripts)
 *                          and check every event battle a request_battle asks for (its second
 *                          operand, when it is a number)
 *         -v               name every block
 *
 * The round trips (--verify-scripts, tests/scripting) prove that the bytes a list carries
 * come back; they cannot see bytes no list carries. On 2026-12-13 epevent's event battles
 * carried 72 rows of 256, every round trip passed, and a mod's edits of rows 72 to 255
 * were refused. This check walks every enemy file the way the game reads it and accounts
 * for each byte: the {id, offset} table, the list the enemy scripts find
 * (skies_enemy_block_find: formations, encounter routes, event rows), the enemy records
 * the table points at, and the space the disc leaves unused (all 0xFF). A byte that is
 * none of these, or a list that stops before the next thing in its block, fails.
 *
 * It also checks what points into the lists: each route's formations against its map's
 * formations, and (with --scripts) each request_battle's row against the event rows.
 *
 * Exits 1 when anything fails.
 */

#include "enemy_program.h"
#include "enemy_tables.h"
#include "scripting.h"
#include "tables.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FORMATION_TABLE 0x54u /* an .enp block's {id, offset} pairs (0x2A0 bytes) */
#define EVENT_TABLE 0xC8u     /* epevent's (0x640 bytes) */

static int verbose, failures;

static void fail(const char *format, const char *where, const char *detail) {
    failures++;
    if (failures <= 40) {
        printf("FAIL %s: ", where);
        printf(format, detail);
        printf("\n");
    }
}

static uint32_t be32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static unsigned be16(const uint8_t *p) {
    return (unsigned)p[0] << 8 | p[1];
}

static uint8_t *read_file(const char *path, size_t *length) {
    FILE *f = fopen(path, "rb");
    long n;
    uint8_t *data;
    if (f == NULL) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    data = malloc((size_t)n + 1);
    if (data == NULL || fread(data, 1, (size_t)n, f) != (size_t)n) {
        fclose(f);
        free(data);
        return NULL;
    }
    fclose(f);
    data[n] = 0;
    *length = (size_t)n;
    return data;
}

/* AKLZ, as the game's loader decodes it (aklz_decode_slice, src/engine/resource/aklz.c). */
static uint8_t *aklz(uint8_t *data, size_t length, size_t *out_length) {
    size_t size, n = 0, i = 16;
    uint8_t window[4096] = {0}, *out;
    unsigned pos = 0xFEE;
    if (length < 16 || memcmp(data, "AKLZ", 4) != 0) {
        *out_length = length;
        return data;
    }
    size = (size_t)be32(data + 12);
    out = calloc(size + 1, 1);
    while (n < size && i < length) {
        uint8_t flags = data[i++];
        for (int bit = 0; bit < 8 && n < size && i < length; bit++) {
            if (flags >> bit & 1) {
                out[n++] = window[pos] = data[i++];
                pos = (pos + 1) & 0xFFF;
            } else if (i + 1 < length) {
                unsigned low = data[i], high = data[i + 1], offset = low | (high & 0xF0) << 4;
                i += 2;
                for (unsigned k = 0; k < (high & 0xF) + 3 && n < size; k++) {
                    out[n++] = window[pos] = window[(offset + k) & 0xFFF];
                    pos = (pos + 1) & 0xFFF;
                }
            } else {
                break;
            }
        }
    }
    free(data);
    *out_length = n;
    return out;
}

/* The world map's archives (.enp and .ect): {0, 0xFFFF, count, 0xFFFF}, then 0x20-byte
 * entries {name[0x14], offset, size, ...} (battle_data.c). */
static int is_archive(const uint8_t *data, size_t length) {
    return length >= 8 && be16(data) == 0 && be16(data + 2) == 0xFFFF && be16(data + 6) == 0xFFFF;
}

/* --------------------------------------------------------------------------- */
/* Byte accounting */

typedef struct Totals {
    int files, blocks, records, formations, routes, rows, unused_runs;
    size_t bytes, unused;
} Totals;

static Totals totals;

/* Marks [from, to) as accounted for. */
static void own(uint8_t *owned, size_t length, size_t from, size_t to) {
    if (to > length) {
        to = length;
    }
    if (from < to) {
        memset(owned + from, 1, to - from);
    }
}

/* Every byte not owned must be unused space (0xFF), else the block fails. */
static void account(const char *where, const uint8_t *block, const uint8_t *owned, size_t length) {
    size_t i = 0;
    while (i < length) {
        size_t start;
        int other = 0;
        if (owned[i]) {
            i++;
            continue;
        }
        start = i;
        while (i < length && !owned[i]) {
            other |= block[i] != 0xFF;
            i++;
        }
        if (other) {
            char detail[96];
            snprintf(detail, sizeof(detail), "0x%zX to 0x%zX", start, i);
            fail("bytes %s are in no list and no record, and not unused space (0xFF)", where, detail);
        } else {
            totals.unused += i - start;
            totals.unused_runs++;
        }
    }
    totals.bytes += length;
}

/* The formation counts of the .enp blocks, by map, for the routes' check. */
typedef struct MapFormations {
    char map[32];
    int count;
} MapFormations;

static MapFormations maps[256];
static int map_count;
static int world_map_formations = -1; /* the fewest in one block of the world map's archive */

static void note_formations(const char *map, int count) {
    if (map_count < (int)(sizeof(maps) / sizeof(maps[0]))) {
        snprintf(maps[map_count].map, sizeof(maps[map_count].map), "%s", map);
        maps[map_count++].count = count;
    } else {
        fail("%s", map, "more maps than the check keeps");
    }
}

/* An .enp block or epevent: its table, its list (`kind`) and the records. */
static void check_records_block(const char *where, const uint8_t *block, size_t length, int kind, unsigned entries,
                                size_t header, const char *map) {
    SkiesEnemyBlock list;
    uint8_t *owned = calloc(length + 1, 1);
    size_t first = 0;
    int records = 0;

    totals.blocks++;
    if (length < header) {
        fail("%s", where, "shorter than its {id, offset} table");
        free(owned);
        return;
    }
    own(owned, length, 0, header);
    for (unsigned i = 0; i < entries; i++) {
        int32_t id = (int32_t)be32(block + i * 8);
        uint32_t offset = be32(block + i * 8 + 4);
        if (id == -1) {
            continue;
        }
        if (offset < header || offset > length || length - offset < SKIES_ENEMY_RECORD_SIZE) {
            char detail[64];
            snprintf(detail, sizeof(detail), "entry %u points at 0x%X", i, offset);
            fail("%s, outside the block", where, detail);
            continue;
        }
        if (first == 0 || offset < first) {
            first = offset;
        }
        own(owned, length, offset, offset + SKIES_ENEMY_RECORD_SIZE);
        records++;
    }
    totals.records += records;
    if (records == 0) {
        /* No enemies: nothing the enemy scripts read, and the game finds none either. */
        free(owned);
        return;
    }
    if (!skies_enemy_block_find(kind, block, length, &list)) {
        fail("%s", where, "the enemy scripts find no list in it");
    } else {
        size_t end = list.offset + (size_t)list.count * list.layout->record_size;
        own(owned, length, list.offset, end);
        if (list.offset != header || end != first || list.extent != first) {
            char detail[160];
            snprintf(detail, sizeof(detail),
                     "%d entries from 0x%X end at 0x%zX, but the first record is at 0x%zX (the fingerprint covers "
                     "0x%zX)",
                     list.count, list.offset, end, first, list.extent);
            fail("the list does not reach the first record: %s", where, detail);
        }
        if (kind == SKIES_ENEMY_FORMATIONS) {
            totals.formations += list.count;
            if (map != NULL) {
                note_formations(map, list.count);
            } else if (world_map_formations < 0 || list.count < world_map_formations) {
                world_map_formations = list.count;
            }
        } else {
            totals.rows += list.count;
        }
        if (verbose) {
            printf("  %s: %d %s up to 0x%zX, %d records\n", where, list.count, skies_enemy_block_call(kind), first,
                   records);
        }
    }
    account(where, block, owned, length);
    free(owned);
}

/* The route bodies, for the formations' check after every .enp is read. */
typedef struct Routes {
    char where[96];
    char map[32]; /* empty for the world map's */
    uint8_t body[8 * 0x84];
} Routes;

static Routes *routes;
static int route_count, route_capacity;

static void check_rates_body(const char *where, const uint8_t *body, size_t length, const char *map) {
    SkiesEnemyBlock list;
    totals.blocks++;
    totals.bytes += length;
    if (length >= 2 && body[0] == 'D' && body[1] == 'M') {
        if (verbose) {
            printf("  %s: a DM body, no routes\n", where);
        }
        return;
    }
    if (!skies_enemy_block_find(SKIES_ENEMY_RATES, body, length, &list)) {
        fail("%s", where, "the enemy scripts find no routes in it");
        return;
    }
    totals.routes += list.count;
    if (list.extent != length) {
        char detail[96];
        snprintf(detail, sizeof(detail), "%d routes cover 0x%zX of its 0x%zX bytes", list.count, list.extent, length);
        fail("the routes do not reach the body's end: %s", where, detail);
    }
    if (route_count == route_capacity) {
        route_capacity = route_capacity ? route_capacity * 2 : 64;
        routes = realloc(routes, (size_t)route_capacity * sizeof(*routes));
    }
    snprintf(routes[route_count].where, sizeof(routes[route_count].where), "%s", where);
    snprintf(routes[route_count].map, sizeof(routes[route_count].map), "%s", map != NULL ? map : "");
    memcpy(routes[route_count].body, body, length < sizeof(routes->body) ? length : sizeof(routes->body));
    route_count++;
}

/* The map a field file belongs to: "a103e" of field/a103e_ep.enp and field/a103e.ect. */
static void map_of(const char *relative, char *map, size_t size) {
    const char *name = strrchr(relative, '/') ? strrchr(relative, '/') + 1 : relative;
    size_t n = 0;
    while (name[n] != 0 && name[n] != '_' && name[n] != '.' && n + 1 < size) {
        n++;
    }
    memcpy(map, name, n);
    map[n] = 0;
}

static void check_file(void *context, const char *path, const char *relative) {
    const char *name = strrchr(relative, '/') ? strrchr(relative, '/') + 1 : relative;
    size_t length;
    uint8_t *data;
    char map[32], where[160];
    (void)context;

    if ((strstr(relative, "battle/") != relative && strstr(relative, "field/") != relative) ||
        !(strcmp(name, "epevent.evp") == 0 || strstr(name, ".enp") != NULL || strstr(name, ".ect") != NULL ||
          ((strncmp(name, "ecinit", 6) == 0 || strncmp(name, "ebinit", 6) == 0) && strstr(name, ".dat") != NULL))) {
        return;
    }
    data = read_file(path, &length);
    if (data == NULL) {
        fail("%s", relative, "cannot be read");
        return;
    }
    data = aklz(data, length, &length);
    map_of(relative, map, sizeof(map));
    totals.files++;
    if (strcmp(name, "epevent.evp") == 0) {
        check_records_block(relative, data, length, SKIES_ENEMY_EVENTS, EVENT_TABLE, EVENT_TABLE * 8, NULL);
    } else if ((strncmp(name, "ecinit", 6) == 0 || strncmp(name, "ebinit", 6) == 0) && strstr(name, ".dat")) {
        /* One record: its stats and program are the whole file. */
        totals.blocks++;
        totals.records++;
        totals.bytes += length;
        if (length != SKIES_ENEMY_RECORD_SIZE) {
            char detail[64];
            snprintf(detail, sizeof(detail), "0x%zX bytes, not one 0x%X-byte record", length,
                     (unsigned)SKIES_ENEMY_RECORD_SIZE);
            fail("%s", relative, detail);
        }
    } else if (strstr(name, ".enp") != NULL || strstr(name, ".ect") != NULL) {
        int enp = strstr(name, ".enp") != NULL;
        if (is_archive(data, length)) {
            unsigned count = be16(data + 4);
            uint8_t *owned = calloc(length + 1, 1);
            own(owned, length, 0, 8 + 0x20 * (size_t)count);
            for (unsigned i = 0; i < count && 8 + 0x20 * (size_t)(i + 1) <= length; i++) {
                const uint8_t *entry = data + 8 + 0x20 * i;
                uint32_t offset = be32(entry + 0x14), size = be32(entry + 0x18);
                char member[0x15];
                memcpy(member, entry, 0x14);
                member[0x14] = 0;
                snprintf(where, sizeof(where), "%s %s", relative, member);
                if ((uint64_t)offset + size > length) {
                    fail("%s", where, "runs past the archive");
                    continue;
                }
                own(owned, length, offset, (size_t)offset + size);
                if (enp) {
                    check_records_block(where, data + offset, size, SKIES_ENEMY_FORMATIONS, FORMATION_TABLE,
                                        FORMATION_TABLE * 8, NULL);
                } else {
                    check_rates_body(where, data + offset, size, NULL);
                }
            }
            /* Between and after the blocks: alignment only. */
            for (size_t i = 0; i < length; i++) {
                if (!owned[i] && data[i] != 0 && data[i] != 0xFF) {
                    char detail[64];
                    snprintf(detail, sizeof(detail), "byte 0x%zX", i);
                    fail("%s is in no block of the archive", relative, detail);
                    break;
                }
            }
            free(owned);
        } else if (enp) {
            check_records_block(relative, data, length, SKIES_ENEMY_FORMATIONS, FORMATION_TABLE, FORMATION_TABLE * 8,
                                map);
        } else {
            check_rates_body(relative, data, length, map);
        }
    }
    free(data);
}

/* --------------------------------------------------------------------------- */
/* What points into the lists */

static void check_route_formations(void) {
    int checked = 0, world = 0, highest_world = -1;
    for (int r = 0; r < route_count; r++) {
        int formations = -1;
        for (int m = 0; m < map_count; m++) {
            if (strcmp(maps[m].map, routes[r].map) == 0) {
                formations = maps[m].count;
            }
        }
        for (int route = 0; route < 8; route++) {
            const uint8_t *p = routes[r].body + route * 0x84;
            for (int n = 0; n < 32; n++) {
                unsigned formation = be16(p + 4 + 4 * n), weight = be16(p + 6 + 4 * n);
                if (weight == 0) {
                    continue;
                }
                if (routes[r].map[0] == 0) {
                    world++;
                    if ((int)formation > highest_world) {
                        highest_world = (int)formation;
                    }
                } else if (formations >= 0) {
                    checked++;
                    if ((int)formation >= formations) {
                        char detail[96];
                        snprintf(detail, sizeof(detail), "route %d picks formation %u of %d", route + 1, formation,
                                 formations);
                        fail("%s: past its map's formations", routes[r].where, detail);
                    }
                }
            }
        }
    }
    printf("routes' formations: %d choices checked against their map's formations", checked);
    if (world > 0) {
        printf("; the world map's %d choices pick up to formation %d (its blocks hold %d or more)", world,
               highest_world, world_map_formations);
        if (highest_world >= world_map_formations) {
            printf(" -- which block a cell reads is not checked here");
        }
    }
    printf("\n");
}

typedef struct Requests {
    int calls, highest, rows;
    char where[300];
} Requests;

static void read_requests(void *context, const char *path, const char *relative) {
    Requests *requests = context;
    size_t length;
    char *text = (char *)read_file(path, &length), *at;
    if (text == NULL) {
        return;
    }
    /* The row is the second operand: encounter_request_battle keeps it as forced_battle_event,
     * which encounter_scheduler_step passes on as battle_setup.event, the stage that
     * battle_setup_members_and_formation reads epevent's row by. */
    for (at = strstr(text, "request_battle("); at != NULL; at = strstr(at + 1, "request_battle(")) {
        char *comma = strchr(at + 15, ','), *line = strchr(at + 15, '\n'), *start, *end;
        long row;
        if (comma == NULL || (line != NULL && line < comma)) {
            continue;
        }
        start = comma + 1;
        while (*start == ' ') {
            start++;
        }
        row = strtol(start, &end, 10);
        if (end == start || (*end != ',' && *end != ')')) {
            continue; /* an expression, not a number */
        }
        requests->calls++;
        if (row > requests->highest) {
            requests->highest = (int)row;
            snprintf(requests->where, sizeof(requests->where), "%s", relative);
        }
        if (row >= requests->rows && row != 0x7FFFFFFF) {
            char detail[64];
            snprintf(detail, sizeof(detail), "row %ld of %d", row, requests->rows);
            fail("request_battle asks for an event battle past the rows: %s", relative, detail);
        }
    }
    free(text);
}

int main(int argc, char **argv) {
    const char *disc = NULL, *scripts = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0) {
            verbose = 1;
        } else if (strcmp(argv[i], "--scripts") == 0 && i + 1 < argc) {
            scripts = argv[++i];
        } else if (disc == NULL) {
            disc = argv[i];
        } else {
            disc = NULL;
            break;
        }
    }
    if (disc == NULL) {
        fprintf(stderr, "usage: mod_coverage_check <extracted disc>/files [--scripts <scripts folder>] [-v]\n");
        return 2;
    }
    /* A record is its stats and its program, nothing else. */
    if (SKIES_ENEMY_STATS_SIZE + SKIES_PROGRAM_VALUES * 2 != SKIES_ENEMY_RECORD_SIZE ||
        skies_tables_layout("enemy") == NULL || skies_tables_layout("enemy")->record_size != SKIES_ENEMY_STATS_SIZE) {
        fail("%s", "enemy records", "the stats layout and the program do not make up the whole record");
    }
    if (!skies_script_list_files(disc, "", check_file, NULL) || totals.files == 0) {
        fprintf(stderr, "no disc files under %s\n", disc);
        return 2;
    }
    printf("enemy files: %d files, %d blocks, %zu bytes; %d records, %d formations, %d routes, %d event rows; "
           "%zu bytes of unused space (0xFF) in %d runs\n",
           totals.files, totals.blocks, totals.bytes, totals.records, totals.formations, totals.routes, totals.rows,
           totals.unused, totals.unused_runs);
    check_route_formations();
    if (scripts != NULL) {
        char events[1200];
        Requests requests = {0, -1, totals.rows, ""};
        snprintf(events, sizeof(events), "%s/retail/events", scripts);
        if (!skies_script_list_files(events, ".lua", read_requests, &requests) || requests.calls == 0) {
            fail("%s", events, "holds no converted field scripts with request_battle");
        } else {
            printf("request_battle: %d calls ask for rows up to %d (in %s); epevent has %d\n", requests.calls,
                   requests.highest, requests.where, requests.rows);
        }
    }
    if (failures != 0) {
        printf("%d failure(s)\n", failures);
        return 1;
    }
    printf("every byte of every enemy file is in a list a mod can reach, a record, or unused space\n");
    return 0;
}
