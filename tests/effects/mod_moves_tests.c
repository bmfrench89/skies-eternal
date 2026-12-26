/*
 * The bundled mods' new S-moves (docs/new-moves.md): the parts of each move, put through the
 * port's own loaders and held against each other. A move is a record of super_moves
 * (<mod>/tables), its user's action records, its scene and its hit scene (<mod>/effects/bchara),
 * and one archive with every model and camera the two scenes name
 * (<mod>/files/beff/d24<id>0000.mlk). Each part can be right alone and the move still end the
 * game or lose a shot, in the middle of a battle: a scene names a model that the archive lacks,
 * a record asks for a motion file, a command of the hit scene is not for the enemy, a camera has
 * fewer frames than its beat, or two moves share an id or a picture's name. And a new move leaves
 * the disc's own as they are: its files may hold nothing but itself. A made-up disc stands in for
 * the game's files. The folder can be given, for a copy of the mods with a fault in it.
 *
 *     cmake --build --preset units-only --target mod_moves_tests
 *     build/units-only/mod_moves_tests [another mods folder]
 */

#include "platform.h"
#include "../../src/game/include/battle_files.h"
#include "../../src/game/include/model_data.h"
#include "../../src/game/include/texture_data.h"

#include "effect_files.h"
#include "effect_lua.h"
#include "effect_merge.h"
#include "effect_script.h"
#include "scripting.h"
#include "tables.h"

#include <setjmp.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FIRST_SUPER_MOVE 36          /* the magic id of super_moves' record 0 */
#define ATTACK 0x18                  /* the kind of an S-move's scene and of its main record */
#define APPROACH 0x1E                /* the kind of the record that brings the user to the enemies */
#define EXTERNAL_MOTION 0x00080000   /* a record's flag: its motion is a file named for the move */
#define HIT_SLOT 2                   /* what battle_command_params_apply_to_actor takes for a target */
#define FIRST_FREE_ID 5000000        /* model ids no disc file has (docs/modding/models.md) */
#define LAST_FREE_ID 5099999
#define PICTURE_ENTRY 0x2Cu          /* of a model file's texture table */
#define PICTURE_NAME 33

enum { RECORDS, SCENE, HIT, PATCHES };
enum { MAX_MODS = 64, MAX_MOVES = 8, MAX_MEMBERS = 128, MAX_PICTURES = 512, MOTIONS = 2 };

/* A file of a move's archive. */
typedef struct Member {
    int id;
    int frames[MOTIONS]; /* of its first motions, 0 for none; a camera's two are the eye's and the target's */
    int named;           /* by a command of the scene or the hit scene */
} Member;

/* A mod's effects/<name>.lua. */
typedef struct Patch {
    char name[64]; /* "bchara/ma0010_std" */
    SkiesEffectFile file;
} Patch;

typedef struct Move {
    char mod[64], title[17];
    int id; /* the magic id */
    Patch patches[PATCHES];
    int member_count, picture_count;
    Member members[MAX_MEMBERS];
    char pictures[MAX_PICTURES][PICTURE_NAME];
} Move;

static char mods[MAX_MODS][64];
static Move moves[MAX_MOVES];
static int mod_count, move_count, failures;
static const char *root;
static char current[200];  /* what a message is about */
static char reported[600]; /* the last thing the scripts' loaders reported */
static int warnings, quiet;
static jmp_buf stop;

static void fail(const char *format, ...) {
    va_list args;
    failures++;
    printf("FAIL %s: ", current);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

/* The loaders of the tables and the scenes say here what is wrong. */
static void report(int level, const char *message) {
    if (level != SKIES_SCRIPT_INFO && !quiet) {
        warnings++;
        snprintf(reported, sizeof(reported), "%s", message);
    }
}

/* The converters of the game's files say it here, and end the game at a fault. */
void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) {
    va_list args;
    if (level < SKIES_LOG_WARNING) {
        return;
    }
    warnings++;
    printf("%s: %s: ", current, module);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

void skies_exit(int status) { longjmp(stop, status != 0 ? status : 1); }

/* The whole file with a 0 after it, or NULL. */
static uint8_t *read_file(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    uint8_t *data = NULL;
    long size;
    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) == 0 && (size = ftell(file)) >= 0 && fseek(file, 0, SEEK_SET) == 0) {
        data = calloc((size_t)size + 1, 1);
        *length = (size_t)size;
        if (data != NULL && fread(data, 1, *length, file) != *length) {
            free(data);
            data = NULL;
        }
    }
    fclose(file);
    return data;
}

/* ---- The table record ---------------------------------------------------------- */

/* The disc's tables, all zeros: the port's own records of super_moves come after its 26. */
static const unsigned char *no_records(void *context, const SkiesTableDef *table) {
    static unsigned char zeros[1 << 18];
    (void)context;
    return (size_t)table->record_size * table->count <= sizeof(zeros) ? zeros : NULL;
}

static const char *no_text(void *context, unsigned int address) {
    (void)context, (void)address;
    return NULL;
}

static const SkiesTablesSource made_up_disc = {no_records, no_text, NULL, NULL};

/* The tables of `count` mods over the made-up disc, the last of them first when `backwards`. */
static SkiesTables *load_tables(char (*const *names)[64], int count, int backwards) {
    static char paths[MAX_MOVES][1200];
    const char *folders[MAX_MOVES], *labels[MAX_MOVES];
    for (int i = 0; i < count; i++) {
        const char *mod = *names[backwards ? count - 1 - i : i];
        snprintf(paths[i], sizeof(paths[i]), "%s/%s/tables", root, mod);
        folders[i] = paths[i];
        labels[i] = mod;
    }
    return skies_tables_load_with_mods(&made_up_disc, NULL, folders, labels, count);
}

static const SkiesTableDef *super_moves(void) { return skies_tables_find("super_moves"); }

/* The record of a magic id among loaded tables, and its description. */
static const unsigned char *move_record(const SkiesTables *tables, int id, const char **description) {
    int index = (int)(super_moves() - skies_tables_def(0)), changed = 0;
    unsigned int record = (unsigned int)(id - FIRST_SUPER_MOVE);
    *description = skies_tables_description(tables, index, 0, record);
    return skies_tables_records(tables, index, &changed) + record * super_moves()->record_size;
}

/* A number of a super_moves record; -1000 for a field the schema does not have. */
static int record_number(const unsigned char *record, const char *name) {
    const SkiesTableDef *table = super_moves();
    for (int i = 0; i < table->field_count; i++) {
        const SkiesTableField *f = &table->fields[i];
        const unsigned char *at = record + f->offset;
        if (strcmp(f->name, name) == 0) {
            switch (f->type) {
            case SKIES_TABLE_U8: return at[0];
            case SKIES_TABLE_S8: return (int8_t)at[0];
            case SKIES_TABLE_U16: return at[0] << 8 | at[1];
            case SKIES_TABLE_S16: return (int16_t)(at[0] << 8 | at[1]);
            default: return -1000;
            }
        }
    }
    return -1000;
}

/* Whether a mod's tables alone give the record of a new magic id. Those that name things of the
 * disc (items.x) cannot be read here, and none of them has a move. */
static int gives_record(char (*mod)[64], int id) {
    const char *description;
    const unsigned char *record;
    SkiesTables *tables;
    int gives = 0;
    quiet = 1;
    tables = load_tables(&mod, 1, 0);
    quiet = 0;
    if (tables != NULL) {
        record = move_record(tables, id, &description);
        for (unsigned int i = 0; i < super_moves()->record_size; i++) {
            gives |= record[i] != 0;
        }
        skies_tables_free(tables);
    }
    return gives;
}

/* That a mod's tables leave every S-move but the new one as the disc has it, and who learns it. */
static void check_other_moves(const SkiesTables *tables, int id) {
    static const char *const names[] = {"super_moves", "super_move_learning"};
    SkiesTables *disc = load_tables(NULL, 0, 0);
    for (int n = 0; n < 2 && disc != NULL; n++) {
        const SkiesTableDef *table = skies_tables_find(names[n]);
        int index = (int)(table - skies_tables_def(0)), changed = 0;
        const unsigned char *now = skies_tables_records(tables, index, &changed);
        const unsigned char *then = skies_tables_records(disc, index, &changed);
        for (unsigned int r = 0; r < table->count + table->extra; r++) {
            size_t at = (size_t)r * table->record_size;
            if (r != (unsigned int)(id - FIRST_SUPER_MOVE) &&
                (memcmp(now + at, then + at, table->record_size) != 0 ||
                 skies_tables_description(tables, index, 0, r) != NULL)) {
                fail("it also changes %s [%u], which is move %u's", names[n], r, r + FIRST_SUPER_MOVE);
            }
        }
    }
    skies_tables_free(disc);
}

/* The move's record as its mod gives it. Returns the character whose move it is, or -1. */
static int check_record(Move *move) {
    char(*mod)[64] = &move->mod;
    const char *description;
    const unsigned char *record;
    SkiesTables *tables;
    int user, kind;

    snprintf(current, sizeof(current), "%s, the table record of move %d", move->mod, move->id);
    warnings = 0;
    tables = load_tables(&mod, 1, 0);
    if (tables == NULL || warnings != 0) {
        fail("the port's loader says: %s", reported);
        skies_tables_free(tables);
        return -1;
    }
    record = move_record(tables, move->id, &description);
    snprintf(move->title, sizeof(move->title), "%.16s", (const char *)record);
    user = record_number(record, "user");
    kind = record_number(record, "kind");
    if (move->title[0] == 0) {
        fail("it has no name: there is no such record");
        user = -1;
    } else if (user < 0 || user > 5) {
        fail("user %d is no one of the party", user);
        user = -1;
    }
    if (user >= 0 && (kind < 1 || kind > 2)) {
        fail("kind %d: the battle's list of S-moves shows kinds 1 and 2", kind); /* battle_special_menu_fill */
    }
    if (user >= 0 && record_number(record, "sp") <= 0) {
        fail("it costs no spirit points");
    }
    if (user >= 0 && (description == NULL || description[0] == 0)) {
        fail("it has no description");
    }
    check_other_moves(tables, move->id);
    skies_tables_free(tables);
    return user;
}

/* All the moves' mods on at once, in either order: each keeps the record it has alone. */
static void check_tables_together(void) {
    char(*names[MAX_MOVES])[64];
    for (int i = 0; i < move_count; i++) {
        names[i] = &moves[i].mod;
    }
    for (int backwards = 0; backwards < 2; backwards++) {
        SkiesTables *all;
        snprintf(current, sizeof(current), "the moves' tables together%s", backwards ? ", the last mod first" : "");
        warnings = 0;
        all = load_tables(names, move_count, backwards);
        if (all == NULL || warnings != 0) {
            fail("the port's loader says: %s", reported);
        }
        for (int i = 0; i < move_count && all != NULL; i++) {
            SkiesTables *alone = load_tables(&names[i], 1, 0);
            const char *a, *b;
            if (alone != NULL &&
                (memcmp(move_record(all, moves[i].id, &a), move_record(alone, moves[i].id, &b),
                        super_moves()->record_size) != 0 ||
                 a == NULL || b == NULL || strcmp(a, b) != 0)) {
                fail("move %d is not as %s gives it", moves[i].id, moves[i].mod);
            }
            skies_tables_free(alone);
        }
        skies_tables_free(all);
    }
}

/* ---- The archive --------------------------------------------------------------- */

/* A block as the game's arena gives one. None is freed: the converters remember the blocks they
 * have done by their address. */
static uint8_t *block(const uint8_t *from, size_t size) {
    uint8_t *memory = calloc(size + 64, 1);
    if (memory == NULL) {
        printf("FAIL: out of memory\n");
        exit(1);
    }
    memory += (32 - ((uintptr_t)memory & 31)) & 31;
    memcpy(memory, from, size);
    return memory;
}

static uint32_t host32(const uint8_t *p) {
    uint32_t value;
    memcpy(&value, p, sizeof(value));
    return value;
}

/* A word of a file as it lies on the disc; 0 past its end. */
static uint32_t disc32(const uint8_t *data, uint32_t size, uint32_t at) {
    if (size < 4 || at > size - 4) {
        return 0;
    }
    return (uint32_t)data[at] << 24 | (uint32_t)data[at + 1] << 16 | (uint32_t)data[at + 2] << 8 | data[at + 3];
}

/* The frames of motion `k` of a model file's first record; 0 when it has none. */
static int motion_frames(const uint8_t *data, uint32_t size, uint32_t k) {
    uint32_t list = disc32(data, size, disc32(data, size, 4) + 0x1C);
    uint32_t chunk = k < disc32(data, size, list) ? disc32(data, size, list + 4 + 4 * k) : 0;
    if (chunk == 0 || size < 16 || chunk > size - 16 || memcmp(data + chunk, "NMDM", 4) != 0) {
        return 0;
    }
    return (int)disc32(data, size, chunk + 12); /* its body: the nodes' tracks, then its length */
}

/* Keeps a picture's name, once: several members may share one. Names count whatever their case. */
static void keep_picture(Move *move, const uint8_t *entry) {
    char name[PICTURE_NAME] = "";
    for (int c = 0; c < PICTURE_NAME - 1 && entry[c] != 0; c++) {
        name[c] = (char)(entry[c] >= 'A' && entry[c] <= 'Z' ? entry[c] + 32 : entry[c]);
    }
    for (int i = 0; i < move->picture_count; i++) {
        if (strcmp(move->pictures[i], name) == 0) {
            return;
        }
    }
    if (move->picture_count == MAX_PICTURES) {
        fail("more pictures than this test keeps");
        return;
    }
    memcpy(move->pictures[move->picture_count++], name, sizeof(name));
}

/* A member through the converters, as model_load_register_textures and the loader take it. */
static void convert_member(Move *move, const uint8_t *data, uint32_t size) {
    uint8_t *file = block(data, size);
    uint32_t table, count, at, i;

    skies_texture_archive_to_host(file, size);
    table = host32(file + 0x10);
    count = host32(file + table);
    at = table + 4 + count * PICTURE_ENTRY;
    while (count != 0 && at < size && file[at] == 0) { /* texture_cache_register_archive_texture */
        at++;
    }
    for (i = 0; i < count; i++) {
        const uint8_t *entry = file + table + 4 + i * PICTURE_ENTRY;
        uint32_t length = host32(entry + 0x28);
        if (length < 0x20 || at > size || length > size - at) {
            fail("picture %u of %u is not inside the file", i, count);
            return;
        }
        keep_picture(move, entry);
        skies_texture_image_to_host(file + at);
        at += length;
    }
    if (skies_model_file_to_host(file, size) != 1) {
        fail("model_data.c does not convert it");
    }
}

static void archive_path(char *path, size_t size, const char *mod, int id) {
    snprintf(path, size, "%s/%s/files/beff/d24%03d0000.mlk", root, mod, id); /* "D%02d%03d00" and the part, 00 */
}

/* The members of an open archive; `data` is the file as it lies, `file` its converted copy. */
static void check_members(Move *move, const uint8_t *data, const uint8_t *file, uint32_t size) {
    int16_t header[4];
    memcpy(header, file, sizeof(header));
    if (header[0] != ATTACK || header[1] != move->id || header[3] != -1) {
        fail("its header is (%d, %d, count, %d), not (%d, %d, count, -1)", header[0], header[1], header[3], ATTACK,
             move->id);
    }
    if (header[2] < 1 || header[2] > MAX_MEMBERS || 8 + 16 * (uint32_t)header[2] > size) {
        fail("%d members in %u bytes", header[2], size);
        return;
    }
    for (int i = 0; i < header[2]; i++) {
        const uint8_t *entry = file + 8 + 16 * i;
        uint32_t offset = host32(entry + 4), length = host32(entry + 8);
        Member *member = &move->members[move->member_count];
        int before = warnings, failed = failures;

        member->id = (int)host32(entry);
        snprintf(current, sizeof(current), "%s, model %d of the archive", move->mod, member->id);
        if (member->id < FIRST_FREE_ID || member->id > LAST_FREE_ID) {
            fail("its id is not from %d to %d, which the disc leaves free", FIRST_FREE_ID, LAST_FREE_ID);
        }
        for (int k = 0; k < move->member_count; k++) {
            if (move->members[k].id == member->id) {
                fail("it is in the archive twice"); /* battle_resource_block_keys_unique */
            }
        }
        if (offset > size || length > size - offset) {
            fail("it is not inside the file");
            continue;
        }
        for (int k = 0; k < MOTIONS; k++) {
            member->frames[k] = motion_frames(data + offset, length, (uint32_t)k);
        }
        move->member_count++;
        if (setjmp(stop) == 0) {
            convert_member(move, data + offset, length);
            if (warnings != before && failures == failed) {
                fail("a converter warns (above)");
            }
        } else {
            fail("the game would stop here");
        }
    }
}

static void check_archive(Move *move) {
    char path[1300];
    size_t length = 0;
    uint8_t *data, *file;

    snprintf(current, sizeof(current), "%s, the archive of move %d", move->mod, move->id);
    archive_path(path, sizeof(path), move->mod, move->id);
    data = read_file(path, &length);
    if (data == NULL) {
        fail("%s cannot be read: the battle would load the disc's leftover one", path);
        return;
    }
    file = block(data, length);
    warnings = 0;
    if (setjmp(stop) != 0) {
        fail("the game would stop here");
    } else if (skies_battle_archive_to_host(file, (unsigned int)length) != 1 || warnings != 0) {
        fail("battle_files.c does not convert it");
    } else {
        check_members(move, data, file, (uint32_t)length);
    }
    free(data);
}

static Member *member_of(Move *move, int id) {
    for (int i = 0; i < move->member_count; i++) {
        if (move->members[i].id == id) {
            return &move->members[i];
        }
    }
    return NULL;
}

/* ---- The records and the scenes ------------------------------------------------ */

static const SkiesEffectType *type_of(const SkiesEffectItem *item) {
    return item->type < 0 ? skies_effect_record() : skies_effect_type(0, item->type);
}

/* A field of a command or record; 0 when its type has none of that name. */
static double field(const SkiesEffectItem *item, const char *name) {
    const SkiesEffectType *type = type_of(item);
    for (int i = 0; i < type->fields; i++) {
        const SkiesEffectField *f = skies_effect_field(type, i);
        if (strcmp(f->name, name) == 0) {
            int64_t value = skies_effect_get(item->bytes, f, 0, 0);
            if (f->type == SKIES_EFFECT_F32) {
                uint32_t bits = (uint32_t)value;
                float number;
                memcpy(&number, &bits, sizeof(number));
                return number;
            }
            return (double)value;
        }
    }
    return 0;
}

/* What the battle finds an item by: a scene's kind and move, a record's action and value. */
static void key_of(const SkiesEffectFile *file, int i, int *kind, int *sub) {
    if (file->format == SKIES_EFFECT_COMMANDS) {
        skies_effect_scene_key(file->items[i].bytes, kind, sub);
    } else {
        *kind = (int)field(&file->items[i], "action");
        *sub = skies_effect_kind_has_sub(*kind) ? (int)field(&file->items[i], "value") : SKIES_EFFECT_NO_SUB;
    }
}

static int has_key(const SkiesEffectFile *file, int i, int kind, int sub) {
    int k, s;
    key_of(file, i, &k, &s);
    return k == kind && s == sub;
}

/* Reads a patch as mod_effects.c does when the game starts, which leaves a wrong one out and
 * goes on: the move would then play without it. */
static int read_patch(lua_State *L, const Move *move, Patch *patch) {
    char path[1300], name[100], target[256], error[700];
    size_t length = 0;
    int is_patch = 0, ok = 0;
    uint8_t *text;

    snprintf(name, sizeof(name), "effects/%s.lua", patch->name);
    snprintf(path, sizeof(path), "%s/%s/%s", root, move->mod, name);
    snprintf(current, sizeof(current), "%s, %s", move->mod, name);
    text = read_file(path, &length);
    if (text == NULL) {
        fail("it cannot be read");
        return 0;
    }
    skies_script_add_file_constant(L, patch->name);
    if (!skies_effect_mod_file_from_lua(L, (const char *)text, length, name, &patch->file, &is_patch, target,
                                        sizeof(target), error, sizeof(error))) {
        fail("%s", error);
        memset(&patch->file, 0, sizeof(patch->file));
    } else if (!is_patch) {
        fail("it is a whole file, not a patch");
    } else if (strcmp(target, patch->name) != 0) {
        fail("it patches files.%s, not the file it is named for", target);
    } else {
        ok = 1;
    }
    free(text);
    return ok;
}

/* The flag that asks for a motion file. No command of these scenes needs its own bit of that
 * place either, and none of the Tempest's, which played on a device, has it. */
static void check_flags(const SkiesEffectFile *file, int i) {
    if (((uint32_t)field(&file->items[i], "flags") & EXTERNAL_MOTION) != 0) {
        fail("%s %d (from 0) has flag 0x%X", file->format == SKIES_EFFECT_COMMANDS ? "command" : "record", i,
             EXTERNAL_MOTION);
    }
}

/* A patch holds the new move's own scene or records. With any other key it would take the place of
 * what the disc has for one of its own moves or actions. */
static void check_only_own(const Move *move, int which) {
    const SkiesEffectFile *file = &move->patches[which].file;
    for (int i = 0; i < file->count; i++) {
        int kind, sub;
        key_of(file, i, &kind, &sub);
        if (sub != move->id || (kind != ATTACK && (which != RECORDS || kind != APPROACH))) {
            fail("it also has (0x%X, %d), which is not move %d's: the disc's own would be gone", kind, sub, move->id);
            return;
        }
    }
}

static void check_records(const Move *move) {
    const SkiesEffectFile *file = &move->patches[RECORDS].file;
    int attack = 0, approach = 0;
    snprintf(current, sizeof(current), "%s, effects/%s.lua", move->mod, move->patches[RECORDS].name);
    for (int i = 0; i < file->count; i++) {
        attack += has_key(file, i, ATTACK, move->id);
        approach += has_key(file, i, APPROACH, move->id);
        check_flags(file, i);
    }
    if (attack != 1 || approach != 1) { /* without the first the order is given and nothing plays */
        fail("it has %d records (0x%X, %d) and %d (0x%X, %d), not one of each", attack, ATTACK, move->id, approach,
             APPROACH, move->id);
    }
    check_only_own(move, RECORDS);
}

/* The commands of the scene, or of the hit scene, against the archive. */
static void check_scene(Move *move, int which) {
    const SkiesEffectFile *file = &move->patches[which].file;
    int commands = 0;
    snprintf(current, sizeof(current), "%s, effects/%s.lua", move->mod, move->patches[which].name);
    for (int i = 0; i < file->count; i++) {
        const SkiesEffectItem *item = &file->items[i];
        const char *what = type_of(item)->lua;
        int model = (int)field(item, "model"), start = (int)field(item, "start"), finish = (int)field(item, "finish");
        double step = field(item, "phase_step");
        Member *member;

        commands += has_key(file, i, ATTACK, move->id);
        check_flags(file, i);
        if (which == HIT && (int)field(item, "slot") != HIT_SLOT) {
            fail("command %d (%s) has slot %d: only slot %d is the enemy that is struck", i, what,
                 (int)field(item, "slot"), HIT_SLOT);
        }
        if (model == 0) {
            continue;
        }
        member = member_of(move, model);
        if (member == NULL) {
            fail("command %d (%s) names model %d, which the archive lacks: the game would stop", i, what, model);
            continue;
        }
        member->named = 1;
        if (finish < start) {
            fail("command %d (%s of %d) ends at %d, before it starts at %d", i, what, model, finish, start);
        }
        if (strcmp(what, "motion_camera") == 0) {
            /* battle_key_animation_step_two_stream: past the last key the view stands still */
            for (int k = 0; k < MOTIONS; k++) {
                if (member->frames[k] < finish - start + 1) {
                    fail("camera %d has %d frames of the %s, and its beat runs from %d to %d", model,
                         member->frames[k], k == 0 ? "eye" : "target", start, finish);
                }
            }
        } else if (step > 0 && member->frames[0] > 0) {
            /* battle_attached_effect_tweaked_task: at the last row but one it goes back to the first */
            double last = step * (finish + (int)field(item, "fade_out") - start);
            if (last >= member->frames[0] - 1) {
                fail("model %d moves for %d frames, and command %d shows it past them, to row %.0f", model,
                     member->frames[0], i, last);
            }
        }
    }
    if (commands == 0) {
        fail("it has no scene for move %d", move->id);
    }
    check_only_own(move, which);
}

static void check_all_named(const Move *move) {
    for (int i = 0; i < move->member_count; i++) {
        if (!move->members[i].named) {
            snprintf(current, sizeof(current), "%s, model %d of the archive", move->mod, move->members[i].id);
            fail("no command names it, and the battle loads it all the same");
        }
    }
}

/* ---- The patches in the disc's files ------------------------------------------- */

/* Whether two files hold the same items for a key, in the same order. */
static int same_items(const SkiesEffectFile *a, const SkiesEffectFile *b, int kind, int sub) {
    int i = 0, k = 0;
    for (;; i++, k++) {
        while (i < a->count && !has_key(a, i, kind, sub)) {
            i++;
        }
        while (k < b->count && !has_key(b, k, kind, sub)) {
            k++;
        }
        if (i == a->count || k == b->count) {
            return i == a->count && k == b->count;
        }
        if (a->items[i].type != b->items[k].type ||
            memcmp(a->items[i].bytes, b->items[k].bytes, type_of(&a->items[i])->size) != 0) {
            return 0;
        }
    }
}

/* Every move's patch of the file `name`, put into the made-up file `text` in one order: each
 * move's own scenes or records have to come through whole, and what the file had for other moves
 * and actions has to be as it was. */
static void merge(lua_State *L, const char *name, const char *text, int backwards) {
    SkiesEffectFile file, before;
    uint64_t fingerprint;
    uint8_t *bytes;
    size_t length = 0;
    char error[500];

    snprintf(current, sizeof(current), "%s with the moves in it%s", name, backwards ? ", the last mod first" : "");
    if (!skies_effect_from_lua(L, text, strlen(text), "made up", &file, &fingerprint, error, sizeof(error)) ||
        !skies_effect_from_lua(L, text, strlen(text), "made up", &before, &fingerprint, error, sizeof(error))) {
        fail("the made-up file: %s", error);
        return;
    }
    for (int m = 0; m < move_count; m++) {
        const Move *move = &moves[backwards ? move_count - 1 - m : m];
        for (int p = 0; p < PATCHES; p++) {
            int replaced = 0, added = 0;
            if (strcmp(move->patches[p].name, name) == 0 && move->patches[p].file.count > 0 &&
                !skies_effect_merge(&file, &move->patches[p].file, &replaced, &added, error, sizeof(error))) {
                fail("%s: %s", move->mod, error);
            }
        }
    }
    for (int m = 0; m < move_count; m++) {
        for (int p = 0; p < PATCHES; p++) {
            const SkiesEffectFile *patch = &moves[m].patches[p].file;
            for (int i = 0; i < patch->count && strcmp(moves[m].patches[p].name, name) == 0; i++) {
                int kind, sub;
                key_of(patch, i, &kind, &sub);
                if (!same_items(patch, &file, kind, sub)) {
                    fail("%s's (0x%X, %d) is not all there: another mod has the same", moves[m].mod, kind, sub);
                    break;
                }
            }
        }
    }
    for (int i = 0; i < before.count; i++) {
        int kind, sub, ours = 0;
        key_of(&before, i, &kind, &sub);
        for (int m = 0; m < move_count; m++) {
            ours |= sub == moves[m].id;
        }
        if (!ours && !same_items(&before, &file, kind, sub)) {
            fail("the file's own (0x%X, %d) has changed", kind, sub);
        }
    }
    bytes = skies_effect_build(&file, &length, error, sizeof(error));
    warnings = 0;
    if (bytes == NULL) {
        fail("it does not build: %s", error);
    } else if (setjmp(stop) != 0) {
        fail("the game would stop here");
    } else if (skies_battle_std_to_host(block(bytes, length), (unsigned int)length) != 1 || warnings != 0) {
        fail("battle_files.c does not convert it");
    }
    free(bytes);
    skies_effect_free(&before);
    skies_effect_free(&file);
}

static void check_merges(lua_State *L) {
    static const char *const made_up[][2] = {
        /* without the moves' keys, and with leftovers of the same keys, as the disc's damage.std has */
        {"return effects { scene(move(5)) { upsmoke { start_frame = 1 } }, scene(action(0x05)) { upsmoke { } } }",
         "return effects { scene(move(5)) { upsmoke { start_frame = 1 } }, scene(move(62)) { upsmoke { }, upsmoke { }"
         " }, scene(move(63)) { upsmoke { start_frame = 2 } }, scene(action(0x05)) { upsmoke { } } }"},
        {"return actions { record { action = 0x05 }, record { action = 0x18, value = 60, motion = 64 } }",
         "return actions { record { action = 0x18, value = 62 }, record { action = 0x18, value = 60, motion = 64 },"
         " record { action = 0x1E, value = 63 }, record { action = 0x18, value = 63 } }"},
    };
    for (int m = 0; m < move_count; m++) {
        for (int p = 0; p < PATCHES; p++) {
            const char *name = moves[m].patches[p].name;
            int seen = 0;
            for (int k = 0; k < m * PATCHES + p; k++) {
                seen |= strcmp(moves[k / PATCHES].patches[k % PATCHES].name, name) == 0;
            }
            for (int k = 0; k < 4 && !seen; k++) {
                merge(L, name, made_up[p == RECORDS][k / 2], k % 2);
            }
        }
    }
}

/* ---- The moves beside each other ------------------------------------------------ */

/* The battle finds a model by its id and a picture by its name, over all it has loaded. */
static void check_apart(const Move *a, const Move *b) {
    snprintf(current, sizeof(current), "%s and %s", a->mod, b->mod);
    if (a->id == b->id) {
        fail("both have move %d", a->id);
    }
    for (int i = 0; i < a->member_count; i++) {
        for (int k = 0; k < b->member_count; k++) {
            if (a->members[i].id == b->members[k].id) {
                fail("both have a model %d", a->members[i].id);
            }
        }
    }
    for (int i = 0; i < a->picture_count; i++) {
        for (int k = 0; k < b->picture_count; k++) {
            if (strcmp(a->pictures[i], b->pictures[k]) == 0) {
                fail("both have a picture named %s", a->pictures[i]);
            }
        }
    }
}

/* Called with every file of the mods, in order: the mods' names. */
static void visit(void *context, const char *path, const char *relative) {
    char mod[64];
    (void)context, (void)path;
    if (sscanf(relative, "%63[^/]/", mod) == 1 && strchr(relative, '/') != NULL &&
        (mod_count == 0 || strcmp(mods[mod_count - 1], mod) != 0) && mod_count < MAX_MODS) {
        snprintf(mods[mod_count++], sizeof(mods[0]), "%s", mod);
    }
}

/* A mod has a move when its tables give one of the records that the port adds to super_moves,
 * or when it ships the archive that the battle would load for one. */
static void find_moves(void) {
    int first = FIRST_SUPER_MOVE + (int)super_moves()->count, last = first + (int)super_moves()->extra - 1;
    for (int m = 0; m < mod_count; m++) {
        for (int id = first; id <= last && move_count < MAX_MOVES; id++) {
            char path[1300];
            size_t length = 0;
            uint8_t *archive;
            archive_path(path, sizeof(path), mods[m], id);
            archive = read_file(path, &length);
            if (archive != NULL || gives_record(&mods[m], id)) {
                snprintf(moves[move_count].mod, sizeof(moves[0].mod), "%s", mods[m]);
                moves[move_count++].id = id;
            }
            free(archive);
        }
    }
}

int main(int argc, char **argv) {
    lua_State *L;
    root = argc > 1 ? argv[1] : SKIES_BUNDLED_MODS;
    setbuf(stdout, NULL);
    skies_script_set_reporter(report);
    skies_script_list_files(root, "", visit, NULL);
    find_moves();
    L = skies_effect_open();
    if (L == NULL || move_count < 2) { /* the Sky Sanctum's and the pagoda's: fewer means a wrong folder */
        printf("FAIL: %d new S-moves in %d mods under %s\n", move_count, mod_count, root);
        return 1;
    }
    for (int m = 0; m < move_count; m++) {
        Move *move = &moves[m];
        int user = check_record(move);
        if (user < 0) {
            continue; /* whose files the rest are in is not known */
        }
        /* bchara/ma001.std has Aika's records, ma0010.std her scenes, damage.std every hit scene */
        snprintf(move->patches[RECORDS].name, sizeof(move->patches[0].name), "bchara/ma%03d_std", user);
        snprintf(move->patches[SCENE].name, sizeof(move->patches[0].name), "bchara/ma%03d0_std", user);
        snprintf(move->patches[HIT].name, sizeof(move->patches[0].name), "bchara/damage_std");
        check_archive(move);
        if (read_patch(L, move, &move->patches[RECORDS])) {
            check_records(move);
        }
        if (read_patch(L, move, &move->patches[SCENE]) & read_patch(L, move, &move->patches[HIT])) {
            check_scene(move, SCENE);
            check_scene(move, HIT);
            check_all_named(move);
        }
        printf("%s: move %d, %s: %d commands and %d of its hit, %d models and cameras, %d pictures\n", move->mod,
               move->id, move->title, move->patches[SCENE].file.count, move->patches[HIT].file.count,
               move->member_count, move->picture_count);
    }
    check_tables_together();
    check_merges(L);
    for (int a = 0; a < move_count; a++) {
        for (int b = a + 1; b < move_count; b++) {
            check_apart(&moves[a], &moves[b]);
        }
    }
    for (int m = 0; m < move_count; m++) {
        for (int p = 0; p < PATCHES; p++) {
            skies_effect_free(&moves[m].patches[p].file);
        }
    }
    skies_script_close(L);
    if (failures == 0) {
        printf("the bundled mods' %d new S-moves hold together\n", move_count);
    }
    return failures != 0;
}
