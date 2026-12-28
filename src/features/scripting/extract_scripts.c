/*
 * --extract-scripts <dir> and --verify-scripts <dir>: the player's own disc converted to
 * Lua, and checked (docs/enemy-scripts.md, decision 0023).
 *
 * Nothing converted from a disc is ever committed: the repository holds this converter,
 * and each player runs it on their own disc. It writes <dir>/retail:
 *
 *   names/items.lua                    the items, named as the game tables name them
 *                                      (decision 0025), for the drops
 *   names/moves.lua, names/spells.lua  the constant tables, from the executable's move
 *                                      table enemy_moves (0x24-byte records, name at +0;
 *                                      the first 36 are the spells, so spells.x is a
 *                                      record's number and moves.x its number less 36, the
 *                                      command an enemy program names, battle_move_targeting_code)
 *   battle/ecinitNNN.lua, ...          one file per disc file holding enemy records:
 *   battle/epevent.lua, field/<map>.lua  battle/ecinit%03d.dat and ebinit%03d.dat (one record,
 *                                      enemy NNN and 0x80 + NNN), battle/epevent.evp (a
 *                                      0xC8-entry {id, offset} table) and each .enp (a
 *                                      0x54-entry table, or the world map's archive of them);
 *                                      the layouts are src/formats/battle_data.c's
 *                                      each record is an enemy { source, stats, ai }: its
 *                                      program as ai, and its first 0x8A bytes as stats
 *                                      (config/game_tables.json's "enemy" layout), checked
 *                                      by writing them over a scrambled copy of the record
 *                                      and comparing the bytes
 *                                      and the file's formations (an .enp's) or event
 *                                      battles (epevent's) as one call (enemy_tables.h)
 *   field/<map>_rates.lua              one file per encounter-rate file (.ect): its routes
 *                                      as encounter_rates { ... }, with the same check
 *   ships/rNNNx.lua                    one file per ship-battle rule file (field/r%03d%c.tec),
 *                                      checked by converting it back to the file's rules
 *                                      (ship_api.h) and comparing them
 *   events/, text/, names/files.lua    the field scripts as Lua (field_hook.c, decision 0024)
 *   effects/                           the battle effect files as Lua (effect_extract.c, decision 0028)
 *   extraction.txt                     the converter's version and the counts
 *
 * Before it converts anything it compares every entry of the loaded test and target
 * tables with the function config/script_api.json names, so a wrong row there cannot
 * turn into a wrong name. Each record's program is converted (enemy_program.c), the Lua
 * compiled, and checked against the program on every path (program_check.c); a record
 * the converter refuses, or whose check finds a difference, keeps its disc program and
 * the file says why in a comment. When the files are written, the folder is loaded as
 * the game loads it and every record is checked again against the Lua it now finds:
 * that second pass is --verify-scripts, which can be run on its own after any change to
 * the converter, the API or the files.
 */

#include "platform.h"
#include "../../formats/enemy_program.h"
#include "../../formats/ship_rules.h"
#include "enemy_api.h"
#include "enemy_tables.h"
#include "program_check.h"
#include "script_api_generated.h"
#include "scripting.h"
#include "ship_api.h"
#include "tables.h"

#include "lauxlib.h"
#include "lua.h"

#include <dolphin/dvd.h>

#include <ctype.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::scripts"

#define CONFIG_SIZE 0x20Cu
#define PROGRAM_OFFSET 0x8Au
#define EVENT_ENTRIES 0xC8u
#define ENCOUNTER_ENTRIES 0x54u
#define MOVE_RECORDS 345
#define SPELL_RECORDS 36
#define MOVE_RECORD_SIZE 0x24
#define NAME_SIZE 0x14

extern unsigned char enemy_moves[];
/* The spells and S-moves (0x30-byte records, name at +0), whose number a ship rule's magic
 * play names. */
extern unsigned char magic_records[];
#define ART_RECORD_SIZE 0x30
#define ART_NAME_SIZE 0x11
extern int (*ai_tests[])(int slot, void *member);
extern int (*ai_target_pickers[])(int slot);

/* The functions config/script_api.json names, declared only to take their addresses. */
#define DECLARE(index, name) extern void name(void);
SKIES_API_TEST_FUNCTIONS(DECLARE)
SKIES_API_PICKER_FUNCTIONS(DECLARE)
#undef DECLARE

static uint16_t be16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

static int ends_with(const char *name, const char *suffix) {
    size_t n = strlen(name), s = strlen(suffix);
    if (n < s) {
        return 0;
    }
    for (size_t i = 0; i < s; i++) {
        if (tolower((unsigned char)name[n - s + i]) != tolower((unsigned char)suffix[i])) {
            return 0;
        }
    }
    return 1;
}

static int starts_with(const char *name, const char *prefix) {
    for (; *prefix; prefix++, name++) {
        if (tolower((unsigned char)*name) != tolower((unsigned char)*prefix)) {
            return 0;
        }
    }
    return 1;
}

/* --------------------------------------------------------------------------- */
/* The tables and the names */

static int tables_match(void) {
    int ok = 1;
#define TEST(index, name)                                                                                              \
    if ((uintptr_t)ai_tests[index] != (uintptr_t)name) {                                                          \
        skies_log(SKIES_LOG_ERROR, MODULE, "test %d of ai_tests is not %s (config/script_api.json)", index, #name); \
        ok = 0;                                                                                                        \
    }
#define PICKER(index, name)                                                                                            \
    if ((uintptr_t)ai_target_pickers[index] != (uintptr_t)name) {                                                          \
        skies_log(SKIES_LOG_ERROR, MODULE, "picker %d of ai_target_pickers is not %s (config/script_api.json)", index,     \
                  #name);                                                                                              \
        ok = 0;                                                                                                        \
    }
    SKIES_API_TEST_FUNCTIONS(TEST)
    SKIES_API_PICKER_FUNCTIONS(PICKER)
#undef TEST
#undef PICKER
    return ok;
}

typedef struct Names {
    char spell[SPELL_RECORDS][64];
    char move[MOVE_RECORDS - SPELL_RECORDS][64];
} Names;

static Names names;

/* Each record's constant name; names that more than one record carries get the record's
 * number ("call_allies_29"), so every constant names one record. */
static void name_list(char (*list)[64], int count, int first_record) {
    for (int i = 0; i < count; i++) {
        char text[NAME_SIZE + 1];
        memcpy(text, enemy_moves + (size_t)(first_record + i) * MOVE_RECORD_SIZE, NAME_SIZE);
        text[NAME_SIZE] = 0;
        skies_script_constant_name(text, list[i], 64);
        if (skies_script_is_keyword(list[i])) {
            list[i][0] = 0;
        }
    }
    for (int i = 0; i < count; i++) {
        int shared = 0;
        if (list[i][0] == 0 || strchr(list[i], '#') != NULL) {
            continue;
        }
        for (int j = 0; j < count; j++) {
            if (j != i && strcmp(list[i], list[j]) == 0) {
                shared = 1;
            }
        }
        if (shared) {
            /* Mark every holder, then number them below. */
            char base[64];
            snprintf(base, sizeof(base), "%s", list[i]);
            for (int j = 0; j < count; j++) {
                if (strcmp(list[j], base) == 0) {
                    char numbered[64];
                    snprintf(numbered, sizeof(numbered), "%.50s#%d", base, j);
                    snprintf(list[j], 64, "%s", numbered);
                }
            }
        }
    }
    for (int i = 0; i < count; i++) {
        char *mark = strchr(list[i], '#');
        if (mark != NULL) {
            *mark = '_';
        }
    }
}

static void build_names(void) {
    name_list(names.spell, SPELL_RECORDS, 0);
    name_list(names.move, MOVE_RECORDS - SPELL_RECORDS, SPELL_RECORDS);
}

static void install_names(lua_State *L) {
    static SkiesScriptConstant constants[MOVE_RECORDS];
    int count = 0;
    for (int i = 0; i < MOVE_RECORDS - SPELL_RECORDS; i++) {
        if (names.move[i][0]) {
            constants[count++] = (SkiesScriptConstant){names.move[i], i};
        }
    }
    skies_script_set_constants(L, "moves", constants, count);
    count = 0;
    for (int i = 0; i < SPELL_RECORDS; i++) {
        if (names.spell[i][0]) {
            constants[count++] = (SkiesScriptConstant){names.spell[i], i};
        }
    }
    skies_script_set_constants(L, "spells", constants, count);
}

static int lookup_name(void *context, int is_spell, int number, char *out, size_t size) {
    (void)context;
    if (is_spell && number >= 0 && number < SPELL_RECORDS && names.spell[number][0]) {
        snprintf(out, size, "spells.%s", names.spell[number]);
        return 1;
    }
    if (!is_spell && number >= 0 && number < MOVE_RECORDS - SPELL_RECORDS && names.move[number][0]) {
        snprintf(out, size, "moves.%s", names.move[number]);
        return 1;
    }
    return 0;
}

static int write_text(const char *path, const char *text, size_t length) {
    FILE *file = fopen(path, "wb");
    if (file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot write %s", path);
        return 0;
    }
    fwrite(text, 1, length, file);
    fclose(file);
    return 1;
}

static int write_names(const char *root, const char *table, char (*list)[64], int count, const char *what) {
    char path[1200];
    size_t capacity = 64 * 1024, length = 0;
    char *text = malloc(capacity);
    int ok;

    length += (size_t)snprintf(text + length, capacity - length,
                               "-- %s, from your disc's executable (the move table), for scripts to name them by.\n"
                               "-- Written by --extract-scripts (converter %d); a new extraction replaces it.\n"
                               "return {\n",
                               what, SKIES_ENEMY_CONVERTER_VERSION);
    for (int i = 0; i < count && length + 128 < capacity; i++) {
        if (list[i][0]) {
            length += (size_t)snprintf(text + length, capacity - length, "  %s = %d,\n", list[i], i);
        }
    }
    length += (size_t)snprintf(text + length, capacity - length, "}\n");
    snprintf(path, sizeof(path), "%s/names/%s.lua", root, table);
    ok = write_text(path, text, length);
    free(text);
    return ok;
}

/* --------------------------------------------------------------------------- */
/* The disc's enemy records */

typedef struct Record {
    int id;
    const uint8_t *bytes; /* the 0x20C-byte record, disc byte order */
    const char *block;    /* the archive member it is in, or NULL */
} Record;

typedef void (*RecordVisitor)(void *context, const char *path, const Record *record);

static void visit_table(const uint8_t *block, size_t length, unsigned int entries, const char *member,
                        const char *path, RecordVisitor visit, void *context) {
    uint32_t done[EVENT_ENTRIES];
    unsigned int converted = 0;
    if (length < entries * 8u) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: a table larger than its block; skipped", path);
        return;
    }
    for (unsigned int i = 0; i < entries; i++) {
        int32_t id = (int32_t)be32(block + i * 8);
        uint32_t offset = be32(block + i * 8 + 4);
        unsigned int j;
        if (id == -1) {
            continue;
        }
        if (offset < entries * 8u || offset > length || length - offset < CONFIG_SIZE) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s: entry %u points outside its block; skipped", path, i);
            continue;
        }
        for (j = 0; j < converted && done[j] != offset; j++) {
        }
        if (j < converted) {
            continue;
        }
        done[converted++] = offset;
        Record record = {id, block + offset, member};
        visit(context, path, &record);
    }
}

static void visit_file(const char *path, const uint8_t *data, size_t length, RecordVisitor visit, void *context) {
    const char *name = strrchr(path, '/') ? strrchr(path, '/') + 1 : path;
    if (ends_with(name, ".dat")) {
        if (length >= CONFIG_SIZE) {
            int number = atoi(name + 6);
            Record record = {starts_with(name, "ebinit") ? 0x80 + number : number, data, NULL};
            visit(context, path, &record);
        }
    } else if (ends_with(name, ".evp")) {
        visit_table(data, length, EVENT_ENTRIES, NULL, path, visit, context);
    } else if (length >= 8 && be16(data) == 0 && be16(data + 2) == 0xFFFF && be16(data + 6) == 0xFFFF) {
        /* The world map's archive of .enp blocks (battle_data.c). */
        unsigned int count = be16(data + 4);
        for (unsigned int i = 0; i < count && 8 + 0x20 * (size_t)(i + 1) <= length; i++) {
            const uint8_t *entry = data + 8 + 0x20 * i;
            uint32_t offset = be32(entry + 0x14), size = be32(entry + 0x18);
            char member[NAME_SIZE + 1];
            if ((uint64_t)offset + size > length) {
                continue;
            }
            memcpy(member, entry, NAME_SIZE);
            member[NAME_SIZE] = 0;
            visit_table(data + offset, size, ENCOUNTER_ENTRIES, member, path, visit, context);
        }
    } else {
        visit_table(data, length, ENCOUNTER_ENTRIES, NULL, path, visit, context);
    }
}

static int is_ship_file(const char *path) {
    return ends_with(path, ".tec");
}

static int is_enemy_file(const char *path) {
    const char *name = strrchr(path, '/') ? strrchr(path, '/') + 1 : path;
    if (is_ship_file(path)) {
        return 1;
    }
    if (starts_with(path, "/battle/")) {
        return ((starts_with(name, "ecinit") || starts_with(name, "ebinit")) && ends_with(name, ".dat")) ||
               ends_with(name, "epevent.evp");
    }
    return ends_with(name, ".enp") || ends_with(name, ".ect");
}

static int is_rates_file(const char *path) {
    return ends_with(path, ".ect");
}

/* The kind of table (enemy_tables.h) a file's blocks hold, or -1. */
static int block_kind(const char *path) {
    if (ends_with(path, ".enp")) {
        return SKIES_ENEMY_FORMATIONS;
    }
    if (ends_with(path, ".ect")) {
        return SKIES_ENEMY_RATES;
    }
    if (ends_with(path, ".evp")) {
        return SKIES_ENEMY_EVENTS;
    }
    return -1;
}

typedef void (*BlockVisitor)(void *context, const char *path, int kind, const uint8_t *block, size_t length,
                             const char *member);

/* Each block of a file: the file itself, or each block of the world map's container
 * (battle_data.c: the same header for its .enp archive and its .ect container). */
static void visit_blocks(const char *path, const uint8_t *data, size_t length, BlockVisitor visit, void *context) {
    int kind = block_kind(path);
    if (kind < 0) {
        return;
    }
    if (length >= 8 && be16(data) == 0 && be16(data + 2) == 0xFFFF && be16(data + 6) == 0xFFFF) {
        unsigned int count = be16(data + 4);
        for (unsigned int i = 0; i < count && 8 + 0x20 * (size_t)(i + 1) <= length; i++) {
            const uint8_t *entry = data + 8 + 0x20 * i;
            uint32_t offset = be32(entry + 0x14), size = be32(entry + 0x18);
            char member[NAME_SIZE + 1];
            if ((uint64_t)offset + size > length) {
                continue;
            }
            memcpy(member, entry, NAME_SIZE);
            member[NAME_SIZE] = 0;
            visit(context, path, kind, data + offset, size, member);
        }
    } else {
        visit(context, path, kind, data, length, NULL);
    }
}

typedef void (*FileVisitor)(void *context, const char *path, const uint8_t *data, size_t length);

/* Every enemy file under `directory`. `entries` is the disc's whole count, 0 from the root.
 * Returns 0 when the player left (scripting.h's skies_progress). */
static int walk(const char *directory, unsigned int entries, FileVisitor visit, void *context) {
    DVDDir dir;
    DVDDirEntry entry;
    int going = 1;
    if (!DVDOpenDir(directory, &dir)) {
        return 1;
    }
    if (entries == 0) {
        entries = dir.next;
    }
    while (going && DVDReadDir(&dir, &entry)) {
        char path[512];
        snprintf(path, sizeof(path), "%s%s%s", directory, strcmp(directory, "/") == 0 ? "" : "/", entry.name);
        if (entry.isDir) {
            going = walk(path, entries, visit, context);
        } else if (is_enemy_file(path)) {
            size_t length;
            unsigned char *data;
            going = skies_progress(dir.location, entries);
            if (!going) {
                break;
            }
            data = skies_disc_read_whole(entry.entryNum, &length);
            if (data == NULL) {
                skies_log(SKIES_LOG_ERROR, MODULE, "cannot read %s", path);
                continue;
            }
            visit(context, path, data, length);
            free(data);
        }
    }
    DVDCloseDir(&dir);
    return going;
}

static void program_of(const Record *record, short program[SKIES_PROGRAM_VALUES]) {
    for (int i = 0; i < SKIES_PROGRAM_VALUES; i++) {
        program[i] = (short)be16(record->bytes + PROGRAM_OFFSET + 2 * i);
    }
}

/* --------------------------------------------------------------------------- */
/* Checking, once per program */

typedef struct Verdict {
    uint64_t fingerprint;
    int passed;
    int refused;
} Verdict;

#define VERDICTS 2048

typedef struct Tally {
    lua_State *L;
    Verdict verdict[VERDICTS];
    int verdicts;
    int records, programs, converted, refused, failed, missing, unfinished;
    int stats, stats_failed, stats_missing; /* records whose stats round-trip, fail, have none */
    int tables, tables_failed, tables_missing; /* formations, rates and event tables, the same */
} Tally;

/* The stats layout (config/game_tables.json's "enemy"), and the disc's names for the
 * references in it (the drops' items). */
static const SkiesTableDef *stats_layout;
static SkiesTableNames *table_names;

/*
 * Checks the stats table on top of the stack (popped) against the record: writes it over a
 * copy of the record whose every written byte is scrambled, and compares the copy with the
 * disc's bytes, so the table must say every byte.
 */
static int stats_round_trip(lua_State *L, const char *where, const uint8_t *record) {
    unsigned char copy[SKIES_ENEMY_RECORD_SIZE];
    char error[512];
    int ok, at;

    memcpy(copy, record, sizeof(copy));
    skies_tables_record_scramble(stats_layout, copy);
    ok = skies_tables_record_apply(L, -1, stats_layout, copy, error, sizeof(error));
    lua_pop(L, 1);
    if (!ok) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: its stats cannot be read back: %s", where, error);
        return 0;
    }
    for (at = 0; at < SKIES_ENEMY_RECORD_SIZE && copy[at] == record[at]; at++) {
    }
    if (at < SKIES_ENEMY_RECORD_SIZE) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: its stats read back give byte +0x%02X as 0x%02X; the disc has 0x%02X",
                  where, at, copy[at], record[at]);
        return 0;
    }
    return 1;
}

static Verdict *find_verdict(Tally *tally, uint64_t fingerprint) {
    for (int i = 0; i < tally->verdicts; i++) {
        if (tally->verdict[i].fingerprint == fingerprint) {
            return &tally->verdict[i];
        }
    }
    return NULL;
}

/* Checks the function on top of the stack (popped) against the program and records it. */
static int check_program(Tally *tally, const char *where, const short *program, uint64_t fingerprint) {
    SkiesProgramCheck check;
    int passed = skies_enemy_program_check(tally->L, program, &check);
    if (!passed) {
        tally->failed++;
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: the Lua differs from the disc program: %s", where, check.message);
    } else if (!check.complete) {
        tally->unfinished++;
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: no difference in %d paths, but the walk did not finish", where,
                  check.paths);
    }
    if (tally->verdicts < VERDICTS) {
        tally->verdict[tally->verdicts++] = (Verdict){fingerprint, passed && check.complete, 0};
    }
    return passed && check.complete;
}

/* --------------------------------------------------------------------------- */
/* Extracting */

typedef struct ShipTally {
    lua_State *L;
    int files, converted, kept, failed, missing;
} ShipTally;

typedef struct Output {
    Tally tally;
    ShipTally ships;
    const char *root;
    char path[512];   /* the disc file being written */
    char *text;
    size_t length, capacity;
    int files;
    uint64_t written_records[1024];
    int written;
} Output;

static void out(Output *output, const char *format, ...) SKIES_PRINTF(2, 3);
static void out(Output *output, const char *format, ...) {
    va_list args;
    for (;;) {
        size_t room = output->capacity - output->length;
        int needed;
        va_start(args, format);
        needed = vsnprintf(output->text + output->length, room, format, args);
        va_end(args);
        if (needed >= 0 && (size_t)needed < room) {
            output->length += (size_t)needed;
            return;
        }
        output->capacity = output->capacity * 2 + (size_t)needed;
        output->text = realloc(output->text, output->capacity);
    }
}

/* The record's name as a comment, when it is plain text. */
static void record_name(const Record *record, char *name, size_t size) {
    size_t n = 0;
    name[0] = 0;
    for (int i = 0; i < NAME_SIZE && record->bytes[i] != 0 && n + 1 < size; i++) {
        unsigned char c = record->bytes[i];
        if (c < 0x20 || c >= 0x7F) {
            name[0] = 0;
            return;
        }
        name[n++] = (char)c;
    }
    name[n] = 0;
}

/*
 * The record's stats as the body of a Lua table, checked by a round trip (stats_round_trip),
 * or NULL (logged) when they fail it. The caller frees it.
 */
static char *record_stats(Tally *tally, const char *where, const Record *record) {
    char *stats = skies_tables_record_to_lua(stats_layout, record->bytes, table_names, 4);
    char *chunk;
    size_t size;
    int ok = 0;

    if (stats == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: its stats cannot be written", where);
        tally->stats_failed++;
        return NULL;
    }
    size = strlen(stats) + 32;
    chunk = malloc(size);
    snprintf(chunk, size, "return {\n%s}", stats);
    if (skies_script_compile(tally->L, chunk, strlen(chunk), where) && skies_script_call(tally->L, 0, 1)) {
        ok = stats_round_trip(tally->L, where, record->bytes);
    } else if (lua_gettop(tally->L) > 0 && lua_isstring(tally->L, -1)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: its stats: %s", where, lua_tostring(tally->L, -1));
    }
    lua_settop(tally->L, 0);
    free(chunk);
    if (!ok) {
        tally->stats_failed++;
        free(stats);
        return NULL;
    }
    tally->stats++;
    return stats;
}

static void extract_record(void *context, const char *path, const Record *record) {
    Output *output = context;
    Tally *tally = &output->tally;
    short program[SKIES_PROGRAM_VALUES];
    uint64_t fingerprint, whole;
    char reason[256], where[640], name[NAME_SIZE + 1];
    char *lua, *stats;
    Verdict *verdict;

    program_of(record, program);
    fingerprint = skies_enemy_program_fingerprint(program);
    whole = skies_enemy_record_fingerprint(record->bytes);
    tally->records++;
    for (int i = 0; i < output->written; i++) {
        if (output->written_records[i] == whole) {
            return; /* the same record twice in one file (a world map archive) */
        }
    }
    if (output->written < 1024) {
        output->written_records[output->written++] = whole;
    }
    snprintf(where, sizeof(where), "%s%s%s, enemy %d", path, record->block ? " " : "",
             record->block ? record->block : "", record->id);
    record_name(record, name, sizeof(name));
    out(output, "\n-- enemy %d%s%s%s%s%s\n", record->id, name[0] ? " (" : "", name, name[0] ? ")" : "",
        record->block ? ", in " : "", record->block ? record->block : "");

    stats = record_stats(tally, where, record);
    if (stats == NULL) {
        out(output, "-- keeps its disc stats: they did not come back as the disc's bytes (the log says why)\n");
    }
    lua = skies_enemy_program_to_lua(program, lookup_name, NULL, 2, reason, sizeof(reason));
    verdict = find_verdict(tally, fingerprint);
    if (lua == NULL) {
        if (verdict == NULL) {
            tally->programs++;
            tally->refused++;
            if (tally->verdicts < VERDICTS) {
                tally->verdict[tally->verdicts++] = (Verdict){fingerprint, 0, 1};
            }
            skies_log(SKIES_LOG_WARNING, MODULE, "%s keeps its disc program: %s", where, reason);
        }
        out(output, "-- keeps its disc program: %s\n", reason);
    } else if (verdict == NULL) {
        size_t size = strlen(lua) + 16;
        char *chunk = malloc(size);
        tally->programs++;
        snprintf(chunk, size, "return %s", lua);
        if (!skies_script_compile(tally->L, chunk, strlen(chunk), where) || !skies_script_call(tally->L, 0, 1)) {
            if (lua_gettop(tally->L) > 0 && lua_isstring(tally->L, -1)) {
                skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s", where, lua_tostring(tally->L, -1));
            }
            lua_settop(tally->L, 0);
            tally->failed++;
            if (tally->verdicts < VERDICTS) {
                tally->verdict[tally->verdicts++] = (Verdict){fingerprint, 0, 0};
            }
        } else {
            check_program(tally, where, program, fingerprint);
        }
        free(chunk);
        verdict = find_verdict(tally, fingerprint);
    }
    if (lua != NULL && (verdict == NULL || !verdict->passed)) {
        out(output, "-- keeps its disc program: its Lua did not pass the check (the log has the difference)\n");
        free(lua);
        lua = NULL;
    }
    if (lua == NULL && stats == NULL) {
        return;
    }
    if (lua != NULL) {
        tally->converted++;
    }
    out(output, "enemy {\n  source = { id = %d, program = 0x%016llX, record = 0x%016llX },\n", record->id,
        (unsigned long long)fingerprint, (unsigned long long)whole);
    if (stats != NULL) {
        out(output, "  stats = {\n%s  },\n", stats);
    }
    if (lua != NULL) {
        out(output, "  ai = %s,\n", lua);
    }
    out(output, "}\n");
    free(lua);
    free(stats);
}


/* --------------------------------------------------------------------------- */
/* Ship-battle rules (field/r%03d%c.tec) */

/* Whether magic_records's first 36 records are the spells enemy_moves starts with, so a
 * magic play's number can be named spells.x; otherwise the converter writes numbers. */
static int ship_spells_agree;

static int arts_match_spells(void) {
    for (int i = 0; i < SPELL_RECORDS; i++) {
        const char *art = (const char *)magic_records + (size_t)i * ART_RECORD_SIZE;
        const char *spell = (const char *)enemy_moves + (size_t)i * MOVE_RECORD_SIZE;
        if (memchr(art, 0, ART_NAME_SIZE) == NULL || memchr(spell, 0, NAME_SIZE) == NULL || strcmp(art, spell) != 0) {
            skies_log(SKIES_LOG_WARNING, MODULE,
                      "spell %d of magic_records is not spell %d of the move table; ship magic is written as numbers", i,
                      i);
            return 0;
        }
    }
    return 1;
}

static int ship_name(void *context, int is_spell, int number, char *out, size_t size) {
    (void)context;
    if (is_spell && ship_spells_agree && number >= 0 && number < SPELL_RECORDS && names.spell[number][0]) {
        snprintf(out, size, "spells.%s", names.spell[number]);
        return 1;
    }
    return 0;
}

/* The disc file's rules, from big-endian bytes; the count, or -1 when it is not a rule file. */
static int ship_rules_of(const uint8_t *data, size_t length, SkiesShipRule *rules, int max) {
    int count;
    if (length < 4 || length % (SKIES_SHIP_RULE_VALUES * 2) != 4 || be16(data + length - 4) != 0xFFFE ||
        be16(data + length - 2) != 0xFFFE) {
        return -1;
    }
    count = (int)(length / (SKIES_SHIP_RULE_VALUES * 2));
    if (count > max) {
        return -1;
    }
    for (int i = 0; i < count; i++) {
        short *v = &rules[i].test;
        for (int k = 0; k < SKIES_SHIP_RULE_VALUES; k++) {
            v[k] = (short)be16(data + (size_t)i * SKIES_SHIP_RULE_VALUES * 2 + (size_t)k * 2);
        }
    }
    return count;
}

/* Converts the registered script back to rules and compares them with the disc's. */
static int ship_round_trip(lua_State *L, const char *path, uint64_t fingerprint, const SkiesShipRule *rules,
                           int count) {
    static SkiesShipRule back[SKIES_SHIP_RULES_MAX];
    char error[512];
    int n = skies_ship_rules_from_lua(L, fingerprint, back, SKIES_SHIP_RULES_MAX, error, sizeof(error));
    if (n < 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: its Lua does not convert back to rules: %s", path, error);
        return 0;
    }
    if (n != count) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: its Lua converts back to %d rules; the disc has %d", path, n, count);
        return 0;
    }
    for (int i = 0; i < count; i++) {
        if (memcmp(&back[i], &rules[i], sizeof(SkiesShipRule)) != 0) {
            const SkiesShipRule *a = &rules[i], *b = &back[i];
            skies_log(SKIES_LOG_ERROR, MODULE,
                      "%s: turn %d, round %d: the disc's rule is {%d, %d, {%d, %d, %d, %d}, {%d, %d, %d, %d}}, its Lua "
                      "converts back to {%d, %d, {%d, %d, %d, %d}, {%d, %d, %d, %d}}",
                      path, i / SKIES_SHIP_ROUNDS + 1, i % SKIES_SHIP_ROUNDS + 1, a->test, a->value, a->pass[0],
                      a->pass[1], a->pass[2], a->pass[3], a->fail[0], a->fail[1], a->fail[2], a->fail[3], b->test,
                      b->value, b->pass[0], b->pass[1], b->pass[2], b->pass[3], b->fail[0], b->fail[1], b->fail[2],
                      b->fail[3]);
            return 0;
        }
    }
    return 1;
}

static void extract_ship(Output *output, const char *path, const uint8_t *data, size_t length) {
    static SkiesShipRule rules[SKIES_SHIP_RULES_MAX];
    ShipTally *ships = &output->ships;
    char reason[256], relative[512], target[1400], folder[1400];
    const char *name = strrchr(path, '/') ? strrchr(path, '/') + 1 : path;
    int count = ship_rules_of(data, length, rules, SKIES_SHIP_RULES_MAX);
    uint64_t fingerprint;
    char *lua, *chunk;
    size_t size;
    int passed = 0;

    if (count < 0) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: not whole rules ending in {-2, -2}; skipped", path);
        return;
    }
    ships->files++;
    fingerprint = skies_ship_rules_fingerprint(rules, count);
    output->length = 0;
    out(output,
        "-- The enemy ship's rules of %s on your disc, converted to Lua by --extract-scripts\n"
        "-- (converter %d) and converted back to the disc's bytes to check them. The rules are\n"
        "-- found by their fingerprint (source.program). A new extraction replaces this file.\n"
        "-- The questions and plays are listed in docs/modding/ship-api.md.\n\n",
        path, SKIES_ENEMY_CONVERTER_VERSION);
    lua = skies_ship_rules_to_lua(rules, count, ship_name, NULL, 2, reason, sizeof(reason));
    if (lua == NULL) {
        ships->kept++;
        skies_log(SKIES_LOG_WARNING, MODULE, "%s keeps its disc rules: %s", path, reason);
        out(output, "-- keeps its disc rules: %s\n", reason);
    } else {
        size = strlen(lua) + 128;
        chunk = malloc(size);
        snprintf(chunk, size, "ship_ai {\n  source = { program = 0x%016llX },\n  turns = %s,\n}\n",
                 (unsigned long long)fingerprint, lua);
        if (skies_script_compile(ships->L, chunk, strlen(chunk), path + 1) && skies_script_call(ships->L, 0, 0)) {
            passed = ship_round_trip(ships->L, path, fingerprint, rules, count);
        } else {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s: its Lua does not load: %s", path,
                      lua_isstring(ships->L, -1) ? lua_tostring(ships->L, -1) : "see above");
        }
        lua_settop(ships->L, 0);
        if (passed) {
            ships->converted++;
            out(output, "%s", chunk);
        } else {
            ships->failed++;
            out(output, "-- keeps its disc rules: its Lua did not convert back to them (the log has the difference)\n");
        }
        free(chunk);
        free(lua);
    }
    snprintf(relative, sizeof(relative), "ships/%s", name);
    if (strrchr(relative, '.') != NULL) {
        snprintf(strrchr(relative, '.'), 5, ".lua");
    }
    snprintf(target, sizeof(target), "%s/%s", output->root, relative);
    snprintf(folder, sizeof(folder), "%s/ships", output->root);
    if (!skies_script_make_folders(folder)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot make %s", folder);
        return;
    }
    if (write_text(target, output->text, output->length)) {
        output->files++;
    }
}

static void verify_ship(ShipTally *ships, const char *path, const uint8_t *data, size_t length) {
    static SkiesShipRule rules[SKIES_SHIP_RULES_MAX];
    int count = ship_rules_of(data, length, rules, SKIES_SHIP_RULES_MAX);
    uint64_t fingerprint;
    char reason[256];
    char *lua;

    if (count < 0) {
        return;
    }
    ships->files++;
    fingerprint = skies_ship_rules_fingerprint(rules, count);
    if (!skies_ship_ai_has(ships->L, fingerprint)) {
        lua = skies_ship_rules_to_lua(rules, count, NULL, NULL, 0, reason, sizeof(reason));
        if (lua == NULL) {
            ships->kept++;
        } else {
            ships->missing++;
            skies_log(SKIES_LOG_ERROR, MODULE, "%s: no ship script for its rules %016llx", path,
                      (unsigned long long)fingerprint);
            free(lua);
        }
        return;
    }
    if (ship_round_trip(ships->L, path, fingerprint, rules, count)) {
        ships->converted++;
    } else {
        ships->failed++;
    }
}

static lua_State *ship_checker_state(void) {
    lua_State *L = skies_script_open(NULL);
    if (L != NULL) {
        skies_ship_api_install(L);
    }
    return L;
}

/* Checks the table registered for `table` (by running its call) against the block. */
static int block_round_trip(lua_State *L, const char *where, const SkiesEnemyBlock *table, const uint8_t *block) {
    char error[512];
    int ok;
    if (!skies_enemy_block_push(L, table->fingerprint, table->kind, NULL)) {
        return -1;
    }
    ok = skies_enemy_block_round_trip(L, -1, table, block, error, sizeof(error));
    lua_pop(L, 1);
    if (!ok) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s", where, error);
    }
    return ok;
}

static void extract_block(void *context, const char *path, int kind, const uint8_t *block, size_t length,
                          const char *member) {
    Output *output = context;
    Tally *tally = &output->tally;
    SkiesEnemyBlock table;
    char where[640];
    char *lua;
    int ok = 0;

    if (!skies_enemy_block_find(kind, block, length, &table)) {
        return;
    }
    snprintf(where, sizeof(where), "%s%s%s, %s", path, member ? " " : "", member ? member : "",
             skies_enemy_block_call(kind));
    lua = skies_enemy_block_to_lua(&table, block);
    if (lua != NULL && skies_script_compile(tally->L, lua, strlen(lua), where) && skies_script_call(tally->L, 0, 0)) {
        ok = block_round_trip(tally->L, where, &table, block) == 1;
    } else if (lua_gettop(tally->L) > 0 && lua_isstring(tally->L, -1)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s", where, lua_tostring(tally->L, -1));
    }
    lua_settop(tally->L, 0);
    out(output, "\n");
    if (member != NULL) {
        out(output, "-- %s\n", member);
    }
    if (ok) {
        tally->tables++;
        out(output, "%s", lua);
    } else {
        tally->tables_failed++;
        out(output, "-- keeps its disc %s: they did not come back as the disc's bytes (the log says why)\n",
            skies_enemy_block_list(kind));
    }
    free(lua);
}

/* The file's path under the folder: the disc's, with `suffix` for its extension. */
static void relative_path(const char *path, const char *suffix, char *relative, size_t size) {
    char *dot;
    snprintf(relative, size, "%s", path + 1);
    dot = strrchr(relative, '.');
    if (dot != NULL) {
        snprintf(dot, size - (size_t)(dot - relative), "%s", suffix);
    }
}

static void write_output(Output *output, const char *relative) {
    char target[1400], folder[1400], *slash;
    snprintf(target, sizeof(target), "%s/%s", output->root, relative);
    snprintf(folder, sizeof(folder), "%s", target);
    slash = strrchr(folder, '/');
    if (slash != NULL) {
        *slash = 0;
    }
    if (!skies_script_make_folders(folder)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot make %s", folder);
        return;
    }
    if (write_text(target, output->text, output->length)) {
        output->files++;
    }
}

static void extract_file(void *context, const char *path, const uint8_t *data, size_t length) {
    Output *output = context;
    char relative[512];

    if (is_ship_file(path)) {
        extract_ship(output, path, data, length);
        return;
    }
    output->length = 0;
    output->written = 0;
    if (is_rates_file(path)) {
        relative_path(path, "_rates.lua", relative, sizeof(relative));
        out(output,
            "-- The encounter rates of %s on your disc, converted to Lua by --extract-scripts\n"
            "-- (converter %d) and read back as the disc's bytes to check them. They are found\n"
            "-- by their fingerprint (source.block). A new extraction replaces this file. The\n"
            "-- fields are listed in docs/modding/tables.md (encounter_route).\n",
            path, SKIES_ENEMY_CONVERTER_VERSION);
        visit_blocks(path, data, length, extract_block, output);
        write_output(output, relative);
        return;
    }
    relative_path(path, ".lua", relative, sizeof(relative));
    out(output,
        "-- The enemy programs of %s on your disc, converted to Lua by --extract-scripts\n"
        "-- (converter %d) and checked against the disc on every path. Each enemy is found by\n"
        "-- its program's fingerprint (source.program). A new extraction replaces this file.\n"
        "-- The questions, pickers and actions are listed in docs/modding/enemy-api.md.\n",
        path, SKIES_ENEMY_CONVERTER_VERSION);
    visit_file(path, data, length, extract_record, output);
    visit_blocks(path, data, length, extract_block, output);
    write_output(output, relative);
}

static lua_State *checker_state(const char *root) {
    lua_State *L = skies_script_open(root);
    if (L != NULL) {
        skies_enemy_api_install(L);
        /* The schema's constant sets and names/items.lua, which the stats name (as
         * enemy_hook.c installs them). */
        skies_tables_install_constants(L, root);
    }
    return L;
}

static void report(int level, const char *message) {
    SkiesLogLevel levels[] = {SKIES_LOG_INFO, SKIES_LOG_WARNING, SKIES_LOG_ERROR};
    skies_log(levels[level < 0 || level > 2 ? 2 : level], MODULE, "%s", message);
}

int skies_extract_scripts(const char *dir) {
    static Output output;
    char root[1100], path[1200];
    int ok;

    skies_script_set_reporter(report);
    stats_layout = skies_tables_layout("enemy");
    if (stats_layout == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "the tables have no \"enemy\" layout; nothing written");
        return 0;
    }
    if (!tables_match()) {
        skies_log(SKIES_LOG_ERROR, MODULE, "config/script_api.json disagrees with the disc's tables; nothing written");
        return 0;
    }
    snprintf(root, sizeof(root), "%s/retail", dir);
    snprintf(path, sizeof(path), "%s/names", root);
    if (!skies_script_make_folders(path)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot make %s", path);
        return 0;
    }
    build_names();
    if (!write_names(root, "moves", names.move, MOVE_RECORDS - SPELL_RECORDS, "Enemy moves") ||
        !write_names(root, "spells", names.spell, SPELL_RECORDS, "Spells")) {
        return 0;
    }
    /* The items, as the game tables name them (decision 0025), for the drops. */
    table_names = skies_tables_names_from_source(skies_tables_game_source());
    if (table_names == NULL || !skies_tables_names_write(table_names, "items", root)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot write %s/names/items.lua", root);
        skies_tables_names_free(table_names);
        table_names = NULL;
        return 0;
    }
    memset(&output, 0, sizeof(output));
    output.root = root;
    output.capacity = 256 * 1024;
    output.text = malloc(output.capacity);
    output.tally.L = checker_state(root);
    if (output.tally.L == NULL) {
        return 0;
    }
    install_names(output.tally.L);
    ship_spells_agree = arts_match_spells();
    output.ships.L = ship_checker_state();
    if (output.ships.L == NULL) {
        skies_script_close(output.tally.L);
        return 0;
    }
    install_names(output.ships.L);
    walk("/", 0, extract_file, &output);
    skies_script_close(output.tally.L);
    skies_script_close(output.ships.L);
    free(output.text);
    skies_tables_names_free(table_names);
    table_names = NULL;
    {
        char summary[512];
        int length = snprintf(summary, sizeof(summary),
                              "converter %d\nfiles %d\nrecords %d\nprograms %d\nconverted programs %d\n"
                              "kept on disc %d\nfailed checks %d\nunfinished checks %d\n"
                              "converted stats %d\nfailed stats checks %d\n"
                              "converted tables %d\nfailed table checks %d\n"
                              "ship rule files %d\nconverted ship rule files %d\nship rule files kept on disc %d\n"
                              "failed ship checks %d\n",
                              SKIES_ENEMY_CONVERTER_VERSION, output.files, output.tally.records,
                              output.tally.programs, output.tally.programs - output.tally.refused - output.tally.failed,
                              output.tally.refused, output.tally.failed, output.tally.unfinished, output.tally.stats,
                              output.tally.stats_failed, output.tally.tables, output.tally.tables_failed,
                              output.ships.files,
                              output.ships.converted, output.ships.kept, output.ships.failed);
        snprintf(path, sizeof(path), "%s/extraction.txt", root);
        write_text(path, summary, (size_t)length);
    }
    skies_log(SKIES_LOG_INFO, MODULE,
              "--extract-scripts: %d files, %d enemy records, %d different programs: %d converted and checked on "
              "every path, %d kept on the disc's program, %d failed the check, %d checks unfinished",
              output.files, output.tally.records, output.tally.programs,
              output.tally.programs - output.tally.refused - output.tally.failed,
              output.tally.refused, output.tally.failed, output.tally.unfinished);
    skies_log(SKIES_LOG_INFO, MODULE,
              "--extract-scripts: %d enemy stats tables (each different record of each file once) written and read "
              "back as the disc's bytes, %d failed",
              output.tally.stats, output.tally.stats_failed);
    skies_log(SKIES_LOG_INFO, MODULE,
              "--extract-scripts: %d formation, encounter-rate and event-battle tables written and read back as the "
              "disc's bytes, %d failed",
              output.tally.tables, output.tally.tables_failed);
    skies_log(SKIES_LOG_INFO, MODULE,
              "--extract-scripts: %d ship rule files: %d converted and converted back to the disc's bytes, %d kept on "
              "the disc's rules, %d failed the check",
              output.ships.files, output.ships.converted, output.ships.kept, output.ships.failed);
    ok = output.tally.failed == 0 && output.tally.unfinished == 0 && output.tally.stats_failed == 0 &&
         output.tally.tables_failed == 0 &&
         output.ships.failed == 0;
    /* The field scripts (field_hook.c, decision 0024). */
    ok = skies_field_scripts_extract(root) && ok;
    /* The battle effect files (src/features/effects, decision 0028). */
    ok = skies_effect_scripts_extract(root) && ok;
    /* Load what was written, as the game will, and check it again. */
    return skies_verify_scripts(dir) && ok;
}

/* --------------------------------------------------------------------------- */
/* Verifying */

typedef struct Verify {
    Tally tally;
    ShipTally ships;
} Verify;

static void verify_record(void *context, const char *path, const Record *record) {
    Verify *verify = context;
    Tally *tally = &verify->tally;
    short program[SKIES_PROGRAM_VALUES];
    uint64_t fingerprint, whole;
    char reason[256], where[640];
    char *lua;

    program_of(record, program);
    fingerprint = skies_enemy_program_fingerprint(program);
    whole = skies_enemy_record_fingerprint(record->bytes);
    tally->records++;
    snprintf(where, sizeof(where), "%s%s%s, enemy %d", path, record->block ? " " : "",
             record->block ? record->block : "", record->id);
    if (!skies_enemy_stats_push(tally->L, whole, NULL)) {
        tally->stats_missing++;
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: no stats for its record %016llx", where, (unsigned long long)whole);
    } else if (stats_round_trip(tally->L, where, record->bytes)) {
        tally->stats++;
    } else {
        tally->stats_failed++;
    }
    if (find_verdict(tally, fingerprint) != NULL) {
        return;
    }
    tally->programs++;
    if (!skies_enemy_ai_push(tally->L, fingerprint)) {
        lua = skies_enemy_program_to_lua(program, lookup_name, NULL, 0, reason, sizeof(reason));
        if (lua == NULL) {
            tally->refused++; /* the converter does not convert it: the disc program plays */
        } else {
            tally->missing++;
            skies_log(SKIES_LOG_ERROR, MODULE, "%s: no script for its program %016llx", where,
                      (unsigned long long)fingerprint);
            free(lua);
        }
        if (tally->verdicts < VERDICTS) {
            tally->verdict[tally->verdicts++] = (Verdict){fingerprint, 0, lua == NULL};
        }
        return;
    }
    if (check_program(tally, where, program, fingerprint)) {
        tally->converted++;
    }
}

static void verify_block(void *context, const char *path, int kind, const uint8_t *block, size_t length,
                         const char *member) {
    Tally *tally = &((Verify *)context)->tally;
    SkiesEnemyBlock table;
    char where[640];
    int ok;

    if (!skies_enemy_block_find(kind, block, length, &table)) {
        return;
    }
    snprintf(where, sizeof(where), "%s%s%s, %s", path, member ? " " : "", member ? member : "",
             skies_enemy_block_call(kind));
    ok = block_round_trip(tally->L, where, &table, block);
    if (ok < 0) {
        tally->tables_missing++;
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: none for its block %016llx", where,
                  (unsigned long long)table.fingerprint);
    } else if (ok) {
        tally->tables++;
    } else {
        tally->tables_failed++;
    }
}

static void verify_file(void *context, const char *path, const uint8_t *data, size_t length) {
    if (is_ship_file(path)) {
        verify_ship(&((Verify *)context)->ships, path, data, length);
        return;
    }
    if (!is_rates_file(path)) {
        visit_file(path, data, length, verify_record, context);
    }
    visit_blocks(path, data, length, verify_block, context);
}

int skies_verify_scripts(const char *dir) {
    static Verify verify;
    char root[1100];

    skies_script_set_reporter(report);
    stats_layout = skies_tables_layout("enemy");
    if (stats_layout == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "the tables have no \"enemy\" layout");
        return 0;
    }
    snprintf(root, sizeof(root), "%s/retail", dir);
    memset(&verify, 0, sizeof(verify));
    build_names();
    verify.tally.L = checker_state(root);
    if (verify.tally.L == NULL) {
        return 0;
    }
    if (skies_enemy_scripts_load(verify.tally.L, root) == 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--verify-scripts: no enemy scripts in %s", root);
        skies_script_close(verify.tally.L);
        return 0;
    }
    verify.ships.L = ship_checker_state();
    if (verify.ships.L == NULL) {
        skies_script_close(verify.tally.L);
        return 0;
    }
    skies_ship_scripts_load(verify.ships.L, root);
    skies_progress_next_walk();
    walk("/", 0, verify_file, &verify);
    skies_script_close(verify.tally.L);
    skies_script_close(verify.ships.L);
    skies_log(SKIES_LOG_INFO, MODULE,
              "--verify-scripts: %d enemy records, %d different programs: %d scripts match their disc program on "
              "every path, %d differ, %d programs have no script, %d are left to the disc's program",
              verify.tally.records, verify.tally.programs, verify.tally.converted, verify.tally.failed,
              verify.tally.missing, verify.tally.refused);
    skies_log(SKIES_LOG_INFO, MODULE,
              "--verify-scripts: %d enemy records' stats read back as the disc's bytes, %d differ, %d records have "
              "no stats",
              verify.tally.stats, verify.tally.stats_failed, verify.tally.stats_missing);
    skies_log(SKIES_LOG_INFO, MODULE,
              "--verify-scripts: %d formation, encounter-rate and event-battle tables read back as the disc's bytes, "
              "%d differ, %d have none",
              verify.tally.tables, verify.tally.tables_failed, verify.tally.tables_missing);
    skies_log(SKIES_LOG_INFO, MODULE,
              "--verify-scripts: %d ship rule files: %d scripts convert back to the disc's bytes, %d differ, %d have "
              "no script, %d are left to the disc's rules",
              verify.ships.files, verify.ships.converted, verify.ships.failed, verify.ships.missing,
              verify.ships.kept);
    int fields = skies_field_scripts_verify(root);
    int effects = skies_effect_scripts_verify(root);
    return effects && verify.tally.failed == 0 && verify.tally.missing == 0 && verify.tally.unfinished == 0 &&
           verify.tally.stats_failed == 0 && verify.tally.stats_missing == 0 && verify.tally.tables_failed == 0 &&
           verify.tally.tables_missing == 0 && verify.ships.failed == 0 &&
           verify.ships.missing == 0 && fields;
}
