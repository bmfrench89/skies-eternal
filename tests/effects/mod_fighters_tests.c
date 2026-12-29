/*
 * The fighters that the bundled mods bring with a model of their own (`model = N` in a mod's
 * enemy scripts, docs/modding/models.md): each one's files, put through the port's own loaders and
 * held against each other. A fighter is a model with its motions (<mod>/files/bchara/mgNNN.mld),
 * the records of its actions (<mod>/effects/bchara/mgNNN_std.lua), the scenes that play with them
 * (mgNNN0_std.lua, and what the ones it aims at show, in damage_std.lua), and the archive of the
 * lights and cameras its scenes name (<mod>/files/beff/f0500KKKK.mlk). Each part can be right
 * alone and the battle still end the game: an action without a record sends the battle's search
 * round in a circle, a record names a motion the model lacks, a scene names a light the archive
 * lacks, or two archives of one battle have the same id. The folder can be given, for a copy of the
 * mods with a fault in it.
 *
 *     cmake --build --preset units-only --target mod_fighters_tests
 *     build/units-only/mod_fighters_tests [another mods folder]
 */

#include "platform.h"

#include "../../src/game/include/model_parts.h"
#include "battle_parts.h"
#include "effect_files.h"
#include "effect_lua.h"
#include "effect_merge.h"
#include "effect_script.h"
#include "scripting.h"
#include "tables.h"

#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FIRST_MODEL 200 /* the numbers of a mod's own models (enemy_api.h) */
#define LAST_MODEL 999
#define KIND_OF_MODEL 0x80 /* an enemy's kind is its model's number and this */
#define MOST_NODES 128
#define ENEMY_MOVE 0x1D
#define ONLY_IN_FILE 0x20000000u  /* CALL EFFECT: a scene of the fighter's own file, by its sub less 300 */
#define FIRST_ONLY_IN_FILE 300
#define LANDS 0x20000000u         /* SET COMMAND: the blow lands now */
#define HOLDS 0x10000000u         /* and what makes the struck one play an event of its own */
#define STARTS_OVER 0x04000000u   /* a record's flag, for the actions of one that is struck */

enum { RECORDS, SCENES, FILES };
enum { MAX_MODS = 64, MAX_FIGHTERS = 16, MAX_ARCHIVES = 32 };

typedef struct Fighter {
    char mod[64], who[80];
    int model, motions;
    SkiesEffectFile files[FILES], hits; /* its records, its scenes, and its mod's damage_std.lua */
    Archive *archive;
} Fighter;

static char mods[MAX_MODS][64];
static Fighter fighters[MAX_FIGHTERS];
static Archive archives[MAX_ARCHIVES]; /* every archive of the mods, the fighters' among them */
static char archive_names[MAX_ARCHIVES][200];
static int mod_count, fighter_count, archive_count;
static const char *root;

/* The game's routines by the names a record may use (battle_action_routine), in the disc's order. */
static int slot_of(const char *name) {
    static const char *const names[] = {"enemy", "entrance", "acting", "reaction"};
    for (int i = 0; i < 4; i++) {
        if (strcmp(names[i], name) == 0) {
            return 14 + i;
        }
    }
    return -1;
}

static uint32_t bits(const SkiesEffectItem *item, const char *name) { return (uint32_t)(int64_t)field(item, name); }

/* The first item with this key, or -1. */
static int find(const SkiesEffectFile *file, int kind, int sub) {
    for (int i = 0; i < file->count; i++) {
        if (has_key(file, i, kind, sub)) {
            return i;
        }
    }
    return -1;
}

static int first_added_move(void) { return (int)skies_tables_find("moves")->count; }

/* ---- The files ------------------------------------------------------------------ */

/* An effect file as mod_effects.c reads it; a fighter's own files are whole, for the disc has none. */
static void read_effects(lua_State *L, const char *mod, const char *name, int patch, SkiesEffectFile *file) {
    char path[1300], target[256], error[700];
    size_t length = 0;
    int is_patch = 0;
    uint8_t *text;

    snprintf(path, sizeof(path), "%s/%s/effects/%s.lua", root, mod, name);
    snprintf(current, sizeof(current), "%s, effects/%s.lua", mod, name);
    text = read_file(path, &length);
    if (text == NULL) {
        if (!patch) {
            fail("it cannot be read: the battle asks for all three files of a fighter");
        }
        return;
    }
    skies_script_add_file_constant(L, name);
    if (!skies_effect_mod_file_from_lua(L, (const char *)text, length, name, file, &is_patch, target, sizeof(target),
                                        error, sizeof(error))) {
        fail("%s", error);
        memset(file, 0, sizeof(*file));
    } else if (is_patch != patch) {
        fail(patch ? "it is a whole file: the disc's hit scenes would be gone" : "it is a patch, of no file");
    }
    free(text);
}

/* The picture with its name, the first of the record's list named ts... The battle makes no window for an
 * enemy without one: no name, and no line of health (battle_member_find_secondary_texture). */
static void check_tag(const uint8_t *data, uint32_t size, uint32_t record) {
    const uint32_t list = disc32(data, size, record + 0x20), entries = disc32(data, size, list);
    const uint32_t table = disc32(data, size, 0x10), pictures = disc32(data, size, table);
    for (uint32_t i = 0; i < disc32(data, size, list + 4); i++) {
        const uint32_t name = disc32(data, size, entries + 12 * i);
        uint32_t at = table + 4 + PICTURE_ENTRY * pictures;
        if (name + 3 > size || memcmp(data + name, "ts", 2) != 0) {
            continue;
        }
        while (at < size && data[at] == 0) {
            at++;
        }
        for (uint32_t p = 0; p < pictures; p++) {
            const uint32_t entry = table + 4 + PICTURE_ENTRY * p;
            if (strncmp((const char *)data + entry, (const char *)data + name, PICTURE_NAME - 1) == 0) {
                /* GCIX and its 16 bytes, then GVRT, a length, the format, the width and the height */
                const uint32_t format = disc32(data, size, at + 0x18), sides = disc32(data, size, at + 0x1C);
                if (format != 5 || sides != (64u << 16 | 64u)) {
                    fail("its name tag is of format %u and %u by %u: the battle cuts names out of 64 by 64 in format 5",
                         format, sides >> 16, sides & 0xFFFF);
                }
                return;
            }
            at += disc32(data, size, entry + 0x28);
        }
        fail("its name tag's picture is not in the file");
        return;
    }
    fail("it has no name tag (a picture named ts...): the battle would show neither its name nor its health");
}

/* ---- The parts a script shows and hides (self.show_part) ------------------------- */

/* A model's tree for the game's own walk (model_parts.h): the addresses in it are places in `nodes`, from 1. */
static NjObject nodes[MOST_NODES];
static int node_count;

void *skies_host_address(unsigned int address) { return address == 0 ? NULL : &nodes[address - 1]; }

static GuestPtr node_from(const uint8_t *data, uint32_t size, uint32_t tree, uint32_t at) {
    const int number = node_count++;
    uint32_t child, next;
    if (number >= MOST_NODES) {
        fail("its tree has more than %d parts", MOST_NODES);
        node_count = MOST_NODES;
        return 0;
    }
    memset(&nodes[number], 0, sizeof(nodes[number]));
    nodes[number].flags = disc32(data, size, tree + at);
    nodes[number].model = disc32(data, size, tree + at + 4) != 0;
    child = disc32(data, size, tree + at + 0x2C);
    next = disc32(data, size, tree + at + 0x30);
    nodes[number].child = child != 0 ? node_from(data, size, tree, child) : 0;
    nodes[number].next = next != 0 ? node_from(data, size, tree, next) : 0;
    return (GuestPtr)number + 1;
}

/* The parts the mod's program shows and hides (self.show_part), in the order they have in each model, by the
 * name enemies.lua has for the number of the first. Nothing in a battle would say a number is wrong: another part
 * of the fighter would come and go. */
static const struct Shown {
    int model;
    const char *name;
    int count, hidden; /* how many in a row, and how many of those the file hides, the last ones */
    int last;          /* it is seen through, so it is drawn after the whole body */
} SHOWN[] = {
    {303, "FIRST_MOON", 6, 5, 0},    /* Utsusemi's mirror has one moon at a time */
    {304, "WIND", 1, 1, 1},          /* Hayate's whirlwind */
    {306, "FIRST_FEATHER", 3, 0, 0}, /* Shirasagi's, which go as she uses them */
    {306, "HALO", 1, 1, 1},          /* and her halo, the part after them */
    {307, "MANTLE", 1, 1, 0},        /* the storm round Raikirin */
    {307, "CHARGE", 1, 1, 1},        /* and what his horn has caught */
    {308, "MIST", 1, 1, 1},          /* the mist that runs from Kiri-orochi's jaws */
    {310, "SPARK", 1, 1, 1},         /* what burns at the end of Cinder Moll's fuse */
    {315, "LAMP", 3, 3, 0},          /* the lamps on Copper Voss's hand */
    {317, "BLADE", 6, 6, 0},         /* Captain Blackwick's blade, burning in each of the six colors */
    {317, "LANTERN", 6, 6, 0},       /* and the lantern in his other hand */
};

/* The number that a mod's enemies.lua gives a name (local NAME = 12), or -1. */
static int script_number(const char *mod, const char *name) {
    char path[1300], line[64], *script;
    const char *at;
    size_t length = 0;
    int number;

    snprintf(path, sizeof(path), "%s/%s/enemies.lua", root, mod);
    script = (char *)read_file(path, &length);
    snprintf(line, sizeof(line), "\nlocal %s = ", name);
    at = script != NULL ? strstr(script, line) : NULL;
    number = at != NULL ? atoi(at + strlen(line)) : -1;
    free(script);
    return number;
}

/* A model with hidden parts is one whose script shows them, and the script counts them as the model does. */
static void check_hidden(const Fighter *one, const uint8_t *data, uint32_t size) {
    uint32_t tree = 0;
    int hidden = 0, drawn = -1, next = -1;

    while (tree + 8 < size && memcmp(data + tree, "NJCM", 4) != 0) {
        tree += 4;
    }
    node_count = 0;
    node_from(data, size, tree + 8, 0);
    for (int i = 0; i < node_count; i++) {
        const NjObject *part = skies_model_part(&nodes[0], i);
        hidden += part != NULL && part->model != 0 && (part->flags & SKIES_PART_HIDDEN) != 0;
        drawn = part != NULL && part->model != 0 ? i : drawn;
    }
    if (skies_model_part(&nodes[0], node_count - 1) == NULL || skies_model_part(&nodes[0], node_count) != NULL ||
        skies_model_part(&nodes[0], -1) != NULL) {
        fail("the walk over its tree does not count its %d parts", node_count);
    }
    for (size_t k = 0; k < sizeof(SHOWN) / sizeof(SHOWN[0]); k++) {
        const struct Shown *row = &SHOWN[k];
        int first;
        if (row->model != one->model) {
            continue;
        }
        first = script_number(one->mod, row->name);
        for (int i = 0; i < row->count; i++) {
            const NjObject *part = skies_model_part(&nodes[0], first + i);
            const int hides = i >= row->count - row->hidden;
            if (part == NULL || part->model == 0 || ((part->flags & SKIES_PART_HIDDEN) != 0) != hides) {
                fail("%s of enemies.lua is %d, and the part %d is not one the file %s", row->name, first, first + i,
                     hides ? "hides" : "shows");
            }
        }
        if (next >= 0 && first != next) {
            fail("%s of enemies.lua is %d, not %d, the part after the row before", row->name, first, next);
        }
        if (row->last && first + row->count - 1 != drawn) {
            fail("%s of enemies.lua is %d, and the last part drawn is the %d", row->name, first, drawn);
        }
        next = first + row->count;
        hidden -= row->hidden;
    }
    if (hidden != 0) {
        fail("%d of its hidden parts are none a script is known to show (SHOWN)", hidden);
    }
}

/* The model through the converters; its motions and its nodes counted. */
static void check_model(Fighter *one) {
    static Archive pictures; /* a fighter's own pictures are its model's: the battle keeps them by the model */
    char path[1300];
    size_t length = 0;
    uint32_t size, list, record;
    uint8_t *data;

    snprintf(path, sizeof(path), "%s/%s/files/bchara/mg%03d.mld", root, one->mod, one->model);
    snprintf(current, sizeof(current), "%s, files/bchara/mg%03d.mld", one->mod, one->model);
    data = read_file(path, &length);
    if (data == NULL) {
        fail("it cannot be read: the battle asks for all three files of a fighter");
        return;
    }
    size = (uint32_t)length;
    if (disc32(data, size, 0) != 1) {
        fail("it has %u records, and a fighter is one", disc32(data, size, 0));
    }
    record = disc32(data, size, 4);
    list = disc32(data, size, record + 0x1C);
    one->motions = (int)disc32(data, size, list);
    for (int k = 0; k < one->motions; k++) {
        if (motion_frames(data, size, (uint32_t)k) < 2) {
            fail("its motion %d has no frames", k);
        }
    }
    check_tag(data, size, record);
    check_hidden(one, data, size);
    pictures.picture_count = 0;
    warnings = 0;
    if (setjmp(stop) != 0) {
        fail("the game would stop here");
    } else {
        convert_member(&pictures, data, size);
        if (warnings != 0) {
            fail("a converter warns (above)");
        }
    }
    free(data);
}

/* ---- The records ---------------------------------------------------------------- */

/* Every action the battle can ask of a fighter that walks, is struck, guards and falls. One without a
 * record makes battle_actor_choose_record_for_motion fall back on the action it was looking for. */
static void check_records(Fighter *one) {
    static const int needed[] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09,
                                 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x20};
    const SkiesEffectFile *file = &one->files[RECORDS];
    snprintf(current, sizeof(current), "%s, effects/bchara/mg%03d_std.lua", one->mod, one->model);
    if (file->format != SKIES_EFFECT_ACTIONS) {
        fail("it has no action records");
        return;
    }
    for (size_t k = 0; k < sizeof(needed) / sizeof(needed[0]); k++) {
        if (find(file, needed[k], SKIES_EFFECT_NO_SUB) < 0) {
            fail("no record for action 0x%02X: the battle would look for it for ever", needed[k]);
        }
    }
    for (int i = 0; i < file->count; i++) {
        const SkiesEffectItem *item = &file->items[i];
        int kind, sub, motion = (int)field(item, "motion");
        key_of(file, i, &kind, &sub);
        if (find(file, kind, sub) != i) {
            fail("two records for (0x%02X, %d)", kind, sub);
        }
        if (kind != 0 && (motion < 0 || motion >= one->motions)) {
            fail("the record of (0x%02X, %d) plays motion %d, and the model has %d", kind, sub, motion, one->motions);
        }
        if (kind == 0x01 && motion == 0) {
            fail("its entrance plays motion 0, which the battle takes for none"); /* battle_enemy_character_task */
        }
        if ((bits(item, "flags") & STARTS_OVER) != 0 && kind != 0x0B && kind != 0x0C && kind != 0x0D && kind != 0x20) {
            fail("action 0x%02X starts over whenever it is asked for: it would not end", kind);
        }
        if (kind == ENEMY_MOVE && find(&one->files[SCENES], kind, sub) < 0) {
            fail("its move %d has no scene", sub);
        }
    }
}

/* ---- The scenes ----------------------------------------------------------------- */

/* A command that has another fighter play a scene: the scene is there, in the file it is looked for in, and the
 * pieces of light it shows are in the archive of the one who calls it. The other guardians' archives are not in
 * memory in this fight, and the battle would read a piece that is not there from nowhere, and end. */
static void check_call(Fighter *one, int i, const SkiesEffectItem *item) {
    int kind = (int)field(item, "second"), sub = (int)field(item, "first_14");
    uint32_t flags = bits(item, "flags");
    if ((flags & ONLY_IN_FILE) != 0) {
        if (find(&one->files[SCENES], kind, sub + FIRST_ONLY_IN_FILE) < 0) {
            fail("command %d calls scene (0x%02X, %d) of this file, which has none", i, kind, sub + FIRST_ONLY_IN_FILE);
        }
    } else if ((flags & 0x8000u) == 0 && kind == ENEMY_MOVE && sub >= first_added_move()) {
        if (find(&one->hits, kind, sub) < 0) {
            fail("command %d calls scene (0x%02X, %d) of damage_std.lua, which has none", i, kind, sub);
        }
        for (int k = 0; k < one->hits.count; k++) {
            int its_kind, its_sub;
            key_of(&one->hits, k, &its_kind, &its_sub);
            if (its_kind == kind && its_sub == sub) {
                check_models(one->archive, &one->hits, k);
            }
        }
    }
}

/* A fighter that fades itself away (CHARA FADE's selector 5) does it under cameras of its scene's own, for as
 * long as the fade lasts: the battle's own camera shows it again every frame. And the battle, which DAMAGE SET
 * holds back, takes it away before the fade ends, or it is seen once more. */
static void check_fade(const SkiesEffectFile *file, int number) {
    const SkiesEffectItem *fade = &file->items[number];
    const float ends = (float)field(fade, "fade_in_start");
    float seen = (float)field(fade, "fade_out_start"), held = -1.0f;
    int kind, sub;

    key_of(file, number, &kind, &sub);
    for (int again = 1; again;) {
        again = 0;
        for (int i = 0; i < file->count; i++) {
            const SkiesEffectItem *item = &file->items[i];
            int its_kind, its_sub;
            key_of(file, i, &its_kind, &its_sub);
            if (its_kind != kind || its_sub != sub) {
                continue;
            }
            if (strcmp(type_of(item)->lua, "motion_camera") == 0 && (float)field(item, "start") <= seen &&
                (float)field(item, "finish") > seen) {
                seen = (float)field(item, "finish");
                again = 1;
            }
            if (strcmp(type_of(item)->lua, "damage_set") == 0) {
                held = (float)field(item, "value_12");
            }
        }
    }
    if (seen < ends) {
        fail("command %d fades it until %.0f, and the scene's own cameras end at %.0f: the battle's undoes the fade",
             number, ends, seen);
    }
    if (held < 0 || held >= ends) {
        fail("command %d ends its fade at %.0f, and the battle goes on at %.0f: it is seen again", number, ends,
             held);
    }
}

/* A part that a scene shows or hides (model_parts.h): one of those its script knows, and in a move of the fighter's
 * own, for in any other scene the game would read the command as its own. */
static void check_part_command(const Fighter *one, int i, const SkiesEffectItem *item, int kind, int sub) {
    const int value = (int)field(item, "value"), number = value < 0 ? -value : value;
    const int record = find(&one->files[RECORDS], kind, sub);

    if (!skies_set_command_is_part(bits(item, "options"), kind, sub) || record < 0) {
        fail("command %d shows a part, but not in the scene of a move of its own", i);
        return;
    }
    for (size_t k = 0; k < sizeof(SHOWN) / sizeof(SHOWN[0]); k++) {
        const int first = SHOWN[k].model == one->model ? script_number(one->mod, SHOWN[k].name) : -1;
        if (first > 0 && number >= first && number < first + SHOWN[k].count) {
            return;
        }
    }
    fail("command %d shows the part %d, which its script knows nothing of", i, number);
}

/* The disc's own SET COMMAND, whatever its bits, never shows a part: only one in a scene of an added move does. */
static void check_part_rule(void) {
    static const struct {
        uint32_t options;
        int event, move, shows;
    } ROWS[] = {
        {0x00040000u, 0x1D, 309, 1}, {0x00040400u, 0x1D, 341, 1}, {0x00040000u, 0x1D, 308, 0},
        {0x00040000u, 0x04, 309, 0}, {0x00040000u, 0x0E, -1, 0},  {0x20040000u, 0x1D, 309, 0},
        {0x10040000u, 0x1D, 309, 0}, {0x20000400u, 0x1D, 309, 0}, {0, 0x1D, 309, 0},
    };
    snprintf(current, sizeof(current), "model_parts.h");
    for (size_t i = 0; i < sizeof(ROWS) / sizeof(ROWS[0]); i++) {
        if (skies_set_command_is_part(ROWS[i].options, ROWS[i].event, ROWS[i].move) != ROWS[i].shows) {
            fail("options 0x%08X in the scene (0x%02X, %d): it %s a part", (unsigned)ROWS[i].options, ROWS[i].event,
                 ROWS[i].move, ROWS[i].shows ? "does not show" : "shows");
        }
    }
}

static void check_scenes(Fighter *one) {
    const SkiesEffectFile *file = &one->files[SCENES];
    snprintf(current, sizeof(current), "%s, effects/bchara/mg%03d0_std.lua", one->mod, one->model);
    if (file->format != SKIES_EFFECT_COMMANDS) {
        fail("it has no scenes");
        return;
    }
    if (find(file, 0x0E, SKIES_EFFECT_NO_SUB) < 0) {
        fail("no scene for its fall (0x0E): the battle would play the common one, and wait for that");
    }
    for (int i = 0; i < file->count; i++) {
        const SkiesEffectItem *item = &file->items[i];
        const char *what = type_of(item)->lua;
        int kind, sub;
        key_of(file, i, &kind, &sub);
        check_models(one->archive, file, i);
        if (strcmp(what, "set_command") == 0 && (bits(item, "options") & (LANDS | HOLDS)) == HOLDS) {
            fail("command %d holds the turn and lands nothing: the one it aims at plays event %d", i,
                 (int)field(item, "value"));
        }
        if (strcmp(what, "set_command") == 0 && (bits(item, "options") & (LANDS | HOLDS)) == 0) {
            check_part_command(one, i, item, kind, sub);
        }
        if (strcmp(what, "call_effect") == 0) {
            check_call(one, i, item);
        }
        if (strcmp(what, "chara_fade") == 0 && (int)field(item, "selector") == 5) {
            check_fade(file, i);
        }
        if (kind == ENEMY_MOVE && sub < FIRST_ONLY_IN_FILE * 2 && find(&one->files[RECORDS], kind, sub) < 0) {
            fail("a scene for move %d, which it has no record for", sub);
        }
    }
}

/* What those a move aims at show: only where a fighter has the move, whose archive has the models. */
static void check_hits(void) {
    for (int f = 0; f < fighter_count; f++) {
        const SkiesEffectFile *file = &fighters[f].hits;
        for (int i = 0; i < file->count; i++) {
            int kind, sub;
            key_of(file, i, &kind, &sub);
            if (kind != ENEMY_MOVE || sub < first_added_move()) {
                continue;
            }
            snprintf(current, sizeof(current), "%s, effects/bchara/damage_std.lua", fighters[f].mod);
            if ((int)field(&file->items[i], "slot") != HIT_SLOT) {
                fail("command %d has slot %d: only slot %d is the one the move aims at", i,
                     (int)field(&file->items[i], "slot"), HIT_SLOT);
            }
            if (find(&fighters[f].files[RECORDS], kind, sub) >= 0) {
                check_models(fighters[f].archive, file, i);
                continue;
            }
            for (int k = 0; k <= fighter_count; k++) {
                if (k == fighter_count) {
                    fail("a scene for move %d, which no fighter has", sub);
                } else if (strcmp(fighters[k].mod, fighters[f].mod) == 0 &&
                           find(&fighters[k].files[RECORDS], kind, sub) >= 0) {
                    break;
                }
            }
        }
    }
}

/* ---- The moves' names and damage ------------------------------------------------- */

/* Every move past the disc's that a fighter has is in its mod's tables. */
static void check_moves(const Fighter *one) {
    const SkiesTableDef *table = skies_tables_find("moves");
    char path[1200];
    const char *folder = path, *label = one->mod;
    const unsigned char *records;
    SkiesTables *tables;
    int changed = 0;

    snprintf(path, sizeof(path), "%s/%s/tables", root, one->mod);
    snprintf(current, sizeof(current), "%s, tables", one->mod);
    warnings = 0;
    tables = skies_tables_load_with_mods(&made_up_disc, NULL, &folder, &label, 1);
    if (tables == NULL || warnings != 0) {
        fail("the port's loader says: %s", reported);
        skies_tables_free(tables);
        return;
    }
    records = skies_tables_records(tables, (int)(table - skies_tables_def(0)), &changed);
    for (int i = 0; i < one->files[RECORDS].count; i++) {
        int kind, sub;
        key_of(&one->files[RECORDS], i, &kind, &sub);
        if (kind == ENEMY_MOVE && sub >= first_added_move() &&
            (sub >= (int)(table->count + table->extra) || records[(size_t)sub * table->record_size] == 0)) {
            fail("mg%03d has a record for move %d, and there is no such move", one->model, sub);
        }
    }
    skies_tables_free(tables);
}

/* ---- All of them ----------------------------------------------------------------- */

/* Called with every file of the mods, in order: the mods' names, their archives and their fighters. */
static void visit(void *context, const char *path, const char *relative) {
    char mod[64];
    const char *name = strrchr(relative, '/');
    int model, end = 0;
    (void)context;
    if (name == NULL || sscanf(relative, "%63[^/]/", mod) != 1) {
        return;
    }
    name++;
    if ((mod_count == 0 || strcmp(mods[mod_count - 1], mod) != 0) && mod_count < MAX_MODS) {
        snprintf(mods[mod_count++], sizeof(mods[0]), "%s", mod);
    }
    if (strstr(relative, "/files/beff/") != NULL && strlen(name) > 4 && strcmp(name + strlen(name) - 4, ".mlk") == 0 &&
        archive_count < MAX_ARCHIVES) {
        snprintf(archive_names[archive_count++], sizeof(archive_names[0]), "%s", relative);
    }
    if ((sscanf(name, "mg%3d.mld%n", &model, &end) == 1 && end > 0 && name[end] == 0) ||
        (sscanf(name, "mg%3d_std.lua%n", &model, &end) == 1 && end > 0 && name[end] == 0) ||
        (sscanf(name, "mg%3d0_std.lua%n", &model, &end) == 1 && end > 0 && name[end] == 0)) {
        for (int i = 0; i < fighter_count; i++) {
            if (fighters[i].model == model && strcmp(fighters[i].mod, mod) == 0) {
                return;
            }
        }
        if (model >= FIRST_MODEL && model <= LAST_MODEL && fighter_count < MAX_FIGHTERS) {
            snprintf(fighters[fighter_count].mod, sizeof(mod), "%s", mod);
            fighters[fighter_count++].model = model;
        }
    }
    (void)path;
}

/* An archive's header names what it is for: an S-move and its number, or nothing for a fighter's. */
static void read_archives(void) {
    for (int a = 0; a < archive_count; a++) {
        char path[1300], mod[64];
        const char *name = strrchr(archive_names[a], '/') + 1;
        int move = 0;
        unsigned int kind = 0;
        sscanf(archive_names[a], "%63[^/]/", mod);
        snprintf(path, sizeof(path), "%s/%s", root, archive_names[a]);
        snprintf(current, sizeof(current), "%s", archive_names[a]);
        if (sscanf(name, "d24%3d0000.mlk", &move) == 1) {
            read_archive(&archives[a], path, mod, 0x18, move);
        } else if (sscanf(name, "f0500%4x.mlk", &kind) == 1) {
            read_archive(&archives[a], path, mod, -1, -1);
            for (int f = 0; f < fighter_count; f++) {
                if (strcmp(fighters[f].mod, mod) == 0 && fighters[f].model + KIND_OF_MODEL == (int)kind) {
                    fighters[f].archive = &archives[a];
                }
            }
        } else {
            fail("not a name the battle asks for");
        }
    }
}

int main(int argc, char **argv) {
    static Archive none;
    lua_State *L;
    root = argc > 1 ? argv[1] : SKIES_BUNDLED_MODS;
    setbuf(stdout, NULL);
    skies_script_set_reporter(report);
    skies_effect_lua_set_slot_lookup(slot_of);
    skies_script_list_files(root, "", visit, NULL);
    L = skies_effect_open();
    if (L == NULL || fighter_count < 2) { /* the pagoda's twins: fewer means a wrong folder */
        printf("FAIL: %d fighters with models of their own in %d mods under %s\n", fighter_count, mod_count, root);
        return 1;
    }
    read_archives();
    check_part_rule();
    for (int f = 0; f < fighter_count; f++) {
        Fighter *one = &fighters[f];
        char name[64];
        snprintf(name, sizeof(name), "bchara/mg%03d_std", one->model);
        read_effects(L, one->mod, name, 0, &one->files[RECORDS]);
        snprintf(name, sizeof(name), "bchara/mg%03d0_std", one->model);
        read_effects(L, one->mod, name, 0, &one->files[SCENES]);
        read_effects(L, one->mod, "bchara/damage_std", 1, &one->hits);
        if (one->archive == NULL) {
            snprintf(current, sizeof(current), "%s, model %d", one->mod, one->model);
            fail("no archive files/beff/f0500%04x.mlk", one->model + KIND_OF_MODEL);
            one->archive = &none;
        }
        check_model(one);
        check_records(one);
        check_scenes(one);
        check_moves(one);
    }
    check_hits();
    for (int f = 0; f < fighter_count; f++) {
        const Fighter *one = &fighters[f];
        for (int i = 0; i < one->archive->member_count; i++) {
            snprintf(current, sizeof(current), "%s, model %d of f0500%04x.mlk", one->mod, one->archive->members[i].id,
                     one->model + KIND_OF_MODEL);
            if (!one->archive->members[i].named) {
                fail("no command names it, and the battle loads it all the same");
            }
        }
        printf("%s: fighter %d: %d motions, %d records, %d commands, %d lights and cameras, %d pictures\n", one->mod,
               one->model, one->motions, one->files[RECORDS].count, one->files[SCENES].count,
               one->archive->member_count, one->archive->picture_count);
    }
    /* one battle may have them all: the twins, and Aika's Dragon Pearl against them */
    for (int a = 0; a < archive_count; a++) {
        for (int b = a + 1; b < archive_count; b++) {
            snprintf(current, sizeof(current), "%s and %s", archive_names[a], archive_names[b]);
            check_archives_apart(&archives[a], &archives[b]);
        }
    }
    for (int f = 0; f < fighter_count; f++) {
        skies_effect_free(&fighters[f].files[RECORDS]);
        skies_effect_free(&fighters[f].files[SCENES]);
        skies_effect_free(&fighters[f].hits);
    }
    skies_script_close(L);
    if (failures == 0) {
        printf("the bundled mods' %d fighters hold together\n", fighter_count);
    }
    return failures != 0;
}
