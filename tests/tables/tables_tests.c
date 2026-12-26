/*
 * Tests of the game tables' Lua codec (decision 0025, docs/game-tables.md) on made-up
 * records only: every table filled with seeded random bytes (texts with quotes, escapes
 * and bytes past their end; floats that are NaN, infinite, negative zero and tiny),
 * extracted, verified byte for byte, and patched. tools/checks.sh builds and runs them
 * under the units-only preset:
 *
 *     cmake --build --preset units-only --target tables_tests
 *     build/units-only/tables_tests [-v]
 */

#include "tables.h"
#include "scripting.h"

#include "lua.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
static int verbose;
static char last_error[4096];

#define CHECK(condition, ...)                                                                                          \
    do {                                                                                                               \
        if (!(condition)) {                                                                                            \
            failures++;                                                                                                \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                                \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
        }                                                                                                              \
    } while (0)

static void capture(int level, const char *message) {
    if (level == SKIES_SCRIPT_ERROR) {
        snprintf(last_error, sizeof(last_error), "%s", message);
    }
    if (verbose) {
        printf("  [report] %s\n", message);
    }
}

/* --------------------------------------------------------------------------- */
/* A made-up disc */

static unsigned char *records[64];
static char titles[64][128][32]; /* what each made-up pointer points at, by table and record */

static uint32_t seed = 0x12345678u;
static uint32_t next_random(void) {
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static const SkiesTableField *field_named(const SkiesTableDef *table, const char *name) {
    for (int i = 0; i < table->field_count; i++) {
        if (strcmp(table->fields[i].name, name) == 0) {
            return &table->fields[i];
        }
    }
    return NULL;
}

static void put_be32(unsigned char *p, uint32_t v) {
    p[0] = (unsigned char)(v >> 24), p[1] = (unsigned char)(v >> 16), p[2] = (unsigned char)(v >> 8), p[3] = (unsigned char)v;
}

static void make_disc(void) {
    for (int t = 0; t < skies_tables_count(); t++) {
        const SkiesTableDef *table = skies_tables_def(t);
        size_t size = (size_t)table->record_size * table->count;
        records[t] = malloc(size);
        for (size_t b = 0; b < size; b++) {
            records[t][b] = (unsigned char)next_random();
        }
        if (table->names != NULL) {
            const SkiesTableField *f = field_named(table, table->name_field);
            for (unsigned r = 0; r < table->count; r++) {
                unsigned char *p = records[t] + (size_t)r * table->record_size + f->offset;
                char text[64];
                if (strcmp(table->name, "crew") == 0 && (r == 3 || r == 5)) {
                    snprintf(text, sizeof(text), "Twin");
                } else if (strcmp(table->names, "items") == 0) {
                    snprintf(text, sizeof(text), "Item %03u", (unsigned)(table->first_id + r));
                } else {
                    snprintf(text, sizeof(text), "%.3s %u", table->name, r);
                }
                if (f->type == SKIES_TABLE_TEXT) {
                    memset(p, 0, (size_t)f->text_size);
                    memcpy(p, text, strlen(text));
                } else {
                    put_be32(p, 0x80400000u + ((uint32_t)t << 12) + r * 0x20u);
                    snprintf(titles[t][r], sizeof(titles[t][r]), "%s", text);
                }
            }
        }
    }
    {
        /* Awkward texts: a quote, a backslash and Shift-JIS; bytes past the end. */
        const SkiesTableDef *weapons = skies_tables_find("weapons");
        unsigned char *name = records[0] + 1 * weapons->record_size;
        memcpy(name, "Q\"\\\x83\x7B", 6);
        memset(name + 6, 0, 11);
        name = records[0] + 2 * weapons->record_size;
        memcpy(name, "Item 002\0\x12\x34", 11);
        memset(name + 11, 0, 6);
    }
    {
        /* Floats the decimal form cannot carry. */
        const SkiesTableDef *characters = skies_tables_find("characters");
        const SkiesTableField *rates = field_named(characters, "rates");
        int t = (int)(characters - skies_tables_def(0));
        unsigned char *p = records[t] + rates->offset;
        put_be32(p, 0x80000000u);      /* -0.0 */
        put_be32(p + 4, 0x7F800000u);  /* infinity */
        put_be32(p + 8, 0x7FC01234u);  /* a NaN with a payload */
        put_be32(p + 12, 0x00000001u); /* the smallest subnormal */
        put_be32(p + 16, 0x3F800000u); /* 1.0 */
    }
}

static const unsigned char *fake_records(void *context, const SkiesTableDef *table) {
    (void)context;
    return records[table - skies_tables_def(0)];
}

static const char *fake_text(void *context, unsigned int address) {
    (void)context;
    uint32_t t = (address - 0x80400000u) >> 12, r = ((address - 0x80400000u) & 0xFFFu) / 0x20u;
    if (address >= 0x80400000u && address % 0x20u == 0 && t < 64 && r < 128) {
        return titles[t][r];
    }
    return NULL;
}

/* The description lists: each word points at a made-up text, 0x80600000 + 4 x its offset
 * from 0x802F6000; the second weapon's text is awkward. */
static const unsigned char *fake_bytes(void *context, unsigned int address, unsigned int size) {
    static unsigned char word[4];
    (void)context;
    if (size != 4 || address < 0x802F6000u || address >= 0x802F8000u) {
        return NULL;
    }
    put_be32(word, 0x80600000u + 4u * (address - 0x802F6000u));
    return word;
}

static const char *fake_description(unsigned int address) {
    static char text[64];
    if (address < 0x80600000u || address >= 0x80608000u) {
        return NULL;
    }
    if (address == 0x80600000u + 4u * (skies_tables_find("weapons")->texts[0].address + 4u - 0x802F6000u)) {
        return "Line\none \"Q\"\x83";
    }
    snprintf(text, sizeof(text), "Text %X", address);
    return text;
}

static const char *fake_text_or_description(void *context, unsigned int address) {
    const char *text = fake_description(address);
    return text != NULL ? text : fake_text(context, address);
}

static const SkiesTablesSource source = {fake_records, fake_text_or_description, NULL, fake_bytes};

static char root[1024];

static void write_patch(const char *text) {
    char path[1200];
    FILE *file;
    snprintf(path, sizeof(path), "%s/tables/zz_patch.lua", root);
    file = fopen(path, "wb");
    fputs(text, file);
    fclose(file);
}

static void remove_patch(void) {
    char path[1200];
    snprintf(path, sizeof(path), "%s/tables/zz_patch.lua", root);
    remove(path);
}

static char *read_file(const char *relative) {
    char path[1200];
    FILE *file;
    long size;
    char *text;
    snprintf(path, sizeof(path), "%s/%s", root, relative);
    file = fopen(path, "rb");
    if (file == NULL) {
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    fseek(file, 0, SEEK_SET);
    text = calloc(1, (size_t)size + 1);
    fread(text, 1, (size_t)size, file);
    fclose(file);
    return text;
}

static int index_of(const char *name) { return (int)(skies_tables_find(name) - skies_tables_def(0)); }

/* --------------------------------------------------------------------------- */

static void test_round_trip(void) {
    SkiesTables *tables;
    char *text;

    remove_patch();
    CHECK(skies_tables_extract(&source, root), "extract and verify: %s", last_error);
    CHECK(skies_tables_verify(&source, root), "verify: %s", last_error);
    tables = skies_tables_load(&source, root);
    CHECK(tables != NULL, "load: %s", last_error);
    for (int t = 0; tables != NULL && t < skies_tables_count(); t++) {
        int changed = 1;
        skies_tables_records(tables, t, &changed);
        CHECK(!changed, "%s changed with nothing edited", skies_tables_def(t)->name);
    }
    skies_tables_free(tables);

    text = read_file("tables/weapons.lua");
    CHECK(text != NULL, "no weapons.lua");
    if (text != NULL) {
        if (verbose) {
            printf("%.1500s\n", text);
        }
        CHECK(strstr(text, "  [items.item_003] = {\n    name = \"Item 003\",\n") != NULL, "weapon 3's key and name");
        CHECK(strstr(text, "name = \"Q\\\"\\\\\\x83{\",") != NULL, "escaped name");
        CHECK(strstr(text, "name = \"Item 002\\x00\\x124\",") != NULL, "bytes past the end");
        CHECK(strstr(text, "member = member.") != NULL || strstr(text, "member = ") != NULL, "member field");
        CHECK(strstr(text, "    description = \"Line\\x0Aone \\\"Q\\\"\\x83\",\n") != NULL, "an awkward description");
        CHECK(strstr(text, "    description = \"Text 80602840\",\n") != NULL, "a description");
        free(text);
    }
    text = read_file("tables/characters.lua");
    CHECK(text != NULL && strstr(text, "rates = { -0.0, { bits = 0x7F800000 }, { bits = 0x7FC01234 }, 1e-45, 1 },") !=
                              NULL,
          "special floats");
    free(text);
    text = read_file("names/crew.lua");
    CHECK(text != NULL && strstr(text, "  twin_3 = 3,\n") != NULL && strstr(text, "  twin_5 = 5,\n") != NULL,
          "shared names are numbered");
    free(text);
    text = read_file("names/shops.lua");
    CHECK(text != NULL && strstr(text, "  sho_7 = 7,\n") != NULL, "names through a pointer");
    free(text);
}

static SkiesTables *load_patch(const char *text) {
    SkiesTables *tables;
    write_patch(text);
    last_error[0] = 0;
    tables = skies_tables_load(&source, root);
    remove_patch();
    return tables;
}

static void test_patches(void) {
    SkiesTables *tables = load_patch(
        "return {\n"
        "  weapons = { [items.item_003] = { attack = 1234 } },\n"
        "  armor = { [items.item_080] = { bonuses = {} }, [items.item_081] = { who = who.vyse | who.fina } },\n"
        "  shops = { [shops.sho_0] = { stock = { items.item_005 } } },\n"
        "  crew = { [crew.twin_5] = { power = 7 } },\n"
        "  characters = { [member.aika] = { rates = { [2] = 1.5 } } },\n"
        "  levels = { [member.gilder] = { levels = { [99] = { 3, -4 } } } },\n"
        "  key_items = { [items.item_320] = { description = \"A key\\nitem\" } },\n"
        "  spells = { [spells.spe_2] = { ship_description = \"At sea\" } },\n"
        "}\n");
    CHECK(tables != NULL, "patch: %s", last_error);
    if (tables != NULL) {
        int changed;
        const unsigned char *w = skies_tables_records(tables, index_of("weapons"), &changed);
        const SkiesTableDef *weapons = skies_tables_find("weapons");
        size_t size = (size_t)weapons->record_size * weapons->count;
        CHECK(changed, "weapons changed");
        for (size_t b = 0; b < size; b++) {
            unsigned char want = records[0][b];
            if (b == 3 * 32 + 24) {
                want = 0x04;
            } else if (b == 3 * 32 + 25) {
                want = 0xD2;
            }
            CHECK(w[b] == want, "weapons byte %u", (unsigned)b);
        }
        {
            const unsigned char *a = skies_tables_records(tables, index_of("armor"), NULL);
            static const unsigned char empty[16] = {0xFF, 0, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0, 0, 0};
            CHECK(memcmp(a + 24, empty, 16) == 0, "armor 80's bonuses emptied");
            CHECK(a[40 + 17] == 40, "armor 81's who: %d", a[40 + 17]);
            CHECK(memcmp(a + 40, records[index_of("armor")] + 40, 17) == 0 &&
                      memcmp(a + 58, records[index_of("armor")] + 58, 22) == 0,
                  "the rest of armor 81 kept");
        }
        {
            const unsigned char *s = skies_tables_records(tables, index_of("shops"), NULL);
            CHECK(s[8] == 0 && s[9] == 5, "shop 0 sells item 5");
            for (int i = 1; i < 48; i++) {
                CHECK(s[8 + 2 * i] == 0xFF && s[9 + 2 * i] == 0xFF, "shop 0's stock %d is -1", i);
            }
        }
        {
            const unsigned char *c = skies_tables_records(tables, index_of("crew"), NULL);
            CHECK(c[5 * 36 + 28] == 0 && c[5 * 36 + 29] == 7, "crew 5's power");
        }
        {
            const unsigned char *c = skies_tables_records(tables, index_of("characters"), NULL);
            const unsigned char *disc = records[index_of("characters")];
            static const unsigned char one_and_a_half[4] = {0x3F, 0xC0, 0, 0};
            CHECK(memcmp(c + 152 + 108 + 4, one_and_a_half, 4) == 0, "Aika's second rate");
            CHECK(memcmp(c + 152 + 108, disc + 152 + 108, 4) == 0 && memcmp(c + 152 + 116, disc + 152 + 116, 12) == 0,
                  "Aika's other rates kept");
        }
        {
            const unsigned char *l = skies_tables_records(tables, index_of("levels"), NULL);
            CHECK(l[5 * 198 + 196] == 3 && l[5 * 198 + 197] == 0xFC, "Gilder's level 99 pair");
        }
        {
            int changed = 1;
            const char *text = skies_tables_description(tables, index_of("key_items"), 0, 0);
            CHECK(text != NULL && strcmp(text, "A key\nitem") == 0, "key item 0's description: %s", text ? text : "none");
            CHECK(skies_tables_description(tables, index_of("key_items"), 0, 1) == NULL, "key item 1's kept");
            CHECK(skies_tables_description(tables, index_of("items"), 0, 0) == NULL, "item 0's kept");
            text = skies_tables_description(tables, index_of("spells"), 1, 2);
            CHECK(text != NULL && strcmp(text, "At sea") == 0 && skies_tables_description(tables, index_of("spells"), 0, 2) == NULL,
                  "spell 2's ship description alone");
            skies_tables_records(tables, index_of("key_items"), &changed);
            CHECK(!changed, "a description leaves the records as they were");
        }
        skies_tables_free(tables);
    }
}

static void test_errors(void) {
    static const struct {
        const char *lua;
        const char *expect;
    } cases[] = {
        {"return { weapons = { [items.item_003] = { atack = 1 } } }", "no field 'atack' (closest: attack)"},
        {"return { weapons = { [items.item_003] = { attack = 70000 } } }", "70000 does not fit an s16"},
        {"return { weapons = { [items.no_such_item] = { attack = 1 } } }", "no constant named 'no_such_item'"},
        {"return { weapons = { [3] = { name = \"far too long for seventeen\" } } }", "do not fit its 17"},
        {"return { weapon = {} }", "no table 'weapon' (closest: weapons)"},
        {"return { weapons = { [9999] = {} } }", "no record 9999 (they are 0 to 79)"},
        {"return { armor = { [80] = { bonuses = { { stat = stat.attack, value = 1 }, x = 1 } } } }", "no gaps or names"},
        {"return { armor = { [80] = { bonuses = { { stat = stat.attack, valu = 1 } } } } }", "no field 'valu'"},
        {"return { weapons = { [0] = { member = member.nobody } } }", "no constant named 'nobody'"},
        {"return { weapons = { [0] = { price = 1.5 } } }", "1.5 is not a whole number"},
        {"return { weapons = { [0] = { price = \"100\" } } }", "a number, not a string"},
        {"return { armor = { [80] = { bonuses = { {}, {}, {}, {}, {} } } } }", "5 entries, but it holds 4"},
        {"return { experience = { [member.vyse] = { levels = { [100] = 1 } } } }", "entries [1] to [99]"},
        {"return 7", "returns { <table> ="},
        {"return { weapons = { [0] = { description = 5 } } }", "description is a string, not a number"},
        {"return { characters = { [0] = { description = \"x\" } } }", "no field 'description'"},
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        SkiesTables *tables = load_patch(cases[i].lua);
        CHECK(tables == NULL, "%s loaded", cases[i].lua);
        CHECK(strstr(last_error, cases[i].expect) != NULL, "%s: the error was \"%s\"", cases[i].lua, last_error);
        skies_tables_free(tables);
    }
}

/* The record-level calls another loader (the enemy records) uses. */
static void test_records(void) {
    const SkiesTableDef *weapons = skies_tables_layout("weapons");
    SkiesTableNames *names = skies_tables_names_from_folder(root);
    SkiesTableNames *built = skies_tables_names_from_source(&source);
    const unsigned char *disc = records[index_of("weapons")] + 3 * weapons->record_size;
    unsigned char copy[64];
    char *lua = skies_tables_record_to_lua(weapons, disc, names, 2);
    char *again = skies_tables_record_to_lua(weapons, disc, built, 2);
    char chunk[8192], error[512];
    lua_State *L = skies_script_open(NULL);

    CHECK(names != NULL && built != NULL && lua != NULL && again != NULL, "names and Lua");
    CHECK(lua != NULL && strncmp(lua, "  name = \"Item 003\",\n", 21) == 0, "record Lua: %.60s", lua ? lua : "");
    CHECK(lua != NULL && again != NULL && strcmp(lua, again) == 0, "names from the folder and from the disc agree");
    skies_tables_install_constants(L, root);
    snprintf(chunk, sizeof(chunk), "return {\n%s}\n", lua ? lua : "");
    memcpy(copy, disc, weapons->record_size);
    skies_tables_record_scramble(weapons, copy);
    CHECK(memcmp(copy, disc, weapons->record_size) != 0, "scrambled");
    CHECK(skies_script_compile(L, chunk, strlen(chunk), "record") && skies_script_call(L, 0, 1), "record compiles");
    CHECK(skies_tables_record_apply(L, -1, weapons, copy, error, sizeof(error)), "apply: %s", error);
    CHECK(memcmp(copy, disc, weapons->record_size) == 0, "the record comes back byte for byte");
    lua_settop(L, 0);
    snprintf(chunk, sizeof(chunk), "return { attack = 70000 }");
    CHECK(skies_script_compile(L, chunk, strlen(chunk), "bad") && skies_script_call(L, 0, 1), "bad compiles");
    CHECK(!skies_tables_record_apply(L, -1, weapons, copy, error, sizeof(error)), "70000 refused");
    CHECK(strstr(error, "weapons.attack: 70000 does not fit an s16") != NULL, "record error: %s", error);
    lua_settop(L, 0);
    skies_script_close(L);
    free(lua);
    free(again);
    skies_tables_names_free(names);
    skies_tables_names_free(built);
}

/* Mods' tables/ folders: over the disc's records alone (no extracted folder), with the
 * constants from the disc's names, in order, a later folder over an earlier one, a
 * missing folder skipped. */
static void test_mods(void) {
    char first[1200], second[1200], missing[1200], path[1300];
    const char *folders[3], *labels[3] = {"mods/first/tables", "mods/missing/tables", "mods/second/tables"};
    SkiesTables *tables;
    FILE *file;

    snprintf(first, sizeof(first), "%s/mods/first/tables", root);
    snprintf(second, sizeof(second), "%s/mods/second/tables", root);
    snprintf(missing, sizeof(missing), "%s/mods/missing/tables", root);
    CHECK(skies_script_make_folders(first) && skies_script_make_folders(second), "cannot make the mods' folders");
    snprintf(path, sizeof(path), "%s/hard.lua", first);
    file = fopen(path, "wb");
    fputs("return { weapons = { [items.item_003] = { attack = 1234, hit = 7 } } }\n", file);
    fclose(file);
    snprintf(path, sizeof(path), "%s/later.lua", second);
    file = fopen(path, "wb");
    fputs("return { weapons = { [items.item_003] = { attack = 99 } } }\n", file);
    fclose(file);
    folders[0] = first;
    folders[1] = missing;
    folders[2] = second;
    last_error[0] = 0;
    tables = skies_tables_load_with_mods(&source, NULL, folders, labels, 3);
    CHECK(tables != NULL, "the mods' tables: %s", last_error);
    if (tables != NULL) {
        int changed = 0;
        const unsigned char *w = skies_tables_records(tables, index_of("weapons"), &changed);
        CHECK(changed && w[3 * 32 + 24] == 0x00 && w[3 * 32 + 25] == 99, "the later mod's attack");
        CHECK(skies_tables_records(tables, index_of("armor"), &changed) != NULL && !changed, "armor unchanged");
        skies_tables_free(tables);
    }
    /* A misspelt name in a mod's file is refused, naming the mod's file. */
    snprintf(path, sizeof(path), "%s/later.lua", second);
    file = fopen(path, "wb");
    fputs("return { weapons = { [items.item_0003] = { attack = 99 } } }\n", file);
    fclose(file);
    last_error[0] = 0;
    tables = skies_tables_load_with_mods(&source, NULL, folders, labels, 3);
    CHECK(tables == NULL && strstr(last_error, "mods/second/tables/later.lua") != NULL, "a mod's error: %s",
          last_error);
    skies_tables_free(tables);
    remove(path);
}

/*
 * A mod reaches the last record of every table (2026-12-13: a list whose count stopped
 * short of the game's, epevent's event battles, dropped a mod's edits of the rest). One
 * mod file gives the last record of each table record 0's fields, keyed by number as a
 * mod may; loaded as the game loads mods, each table must change in its last record and
 * nowhere else, and the key one past the last must be refused. tools/tables/tables.py
 * check proves that each count covers the game's whole table (its symbol, or its file).
 */
static void test_mods_reach_last_records(void) {
    char folder[1200], path[1300];
    const char *folders[1] = {folder}, *labels[1] = {"mods/last/tables"};
    SkiesTableNames *names = skies_tables_names_from_source(&source);
    size_t capacity = 1 << 20, length = 0;
    char *text = malloc(capacity);
    SkiesTables *tables;
    FILE *file;
    lua_State *L = skies_script_open(NULL);

    snprintf(folder, sizeof(folder), "%s/mods/last/tables", root);
    CHECK(skies_script_make_folders(folder) && names != NULL && text != NULL, "the mod's folder and names");
    length += (size_t)snprintf(text + length, capacity - length, "-- Made up: every table's last record.\nreturn {\n");
    for (int t = 0; t < skies_tables_count(); t++) {
        const SkiesTableDef *def = skies_tables_def(t);
        char *lua;
        if (def->count == 0) {
            continue; /* a layout for records found elsewhere */
        }
        lua = skies_tables_record_to_lua(def, records[t], names, 6);
        CHECK(lua != NULL, "%s: record 0 as Lua", def->name);
        length += (size_t)snprintf(text + length, capacity - length, "  %s = {\n    [%lld] = {\n%s    },\n  },\n",
                                   def->name, def->first_id + def->count - 1, lua != NULL ? lua : "");
        free(lua);
    }
    snprintf(text + length, capacity - length, "}\n");
    snprintf(path, sizeof(path), "%s/last.lua", folder);
    file = fopen(path, "wb");
    fputs(text, file);
    fclose(file);
    if (verbose) {
        printf("%.2000s\n", text);
    }

    last_error[0] = 0;
    tables = skies_tables_load_with_mods(&source, NULL, folders, labels, 1);
    CHECK(tables != NULL, "the last records' mod: %s", last_error);
    skies_tables_install_constants(L, root);
    for (int t = 0; tables != NULL && t < skies_tables_count(); t++) {
        const SkiesTableDef *def = skies_tables_def(t);
        size_t last = (size_t)(def->count - 1) * def->record_size, size = (size_t)def->count * def->record_size;
        unsigned char *want;
        const unsigned char *got;
        char *lua, chunk[16384], error[512] = "";
        int changed = 0;
        if (def->count == 0) {
            continue;
        }
        /* What the codec writes for record 0's fields over the disc's last record. */
        want = malloc(size);
        memcpy(want, records[t], size);
        lua = skies_tables_record_to_lua(def, records[t], names, 2);
        snprintf(chunk, sizeof(chunk), "return {\n%s}\n", lua != NULL ? lua : "");
        CHECK(skies_script_compile(L, chunk, strlen(chunk), def->name) && skies_script_call(L, 0, 1) &&
                  skies_tables_record_apply(L, -1, def, want + last, error, sizeof(error)),
              "%s: record 0's Lua over the last record: %s", def->name, error);
        lua_settop(L, 0);
        free(lua);
        CHECK(memcmp(want + last, records[t] + last, def->record_size) != 0, "%s: the edit changes nothing",
              def->name);
        got = skies_tables_records(tables, t, &changed);
        CHECK(changed && memcmp(got, want, size) == 0, "%s: the mod's edit of record %lld (the last) %s", def->name,
              def->first_id + def->count - 1,
              !changed ? "did not reach the game's table" : "changed other bytes too");
        free(want);
    }
    skies_tables_free(tables);
    remove(path);

    /* The key one past the last (its extra records included) is refused, naming the range. */
    for (int t = 0; t < skies_tables_count(); t++) {
        const SkiesTableDef *def = skies_tables_def(t);
        char expect[96];
        if (def->count == 0) {
            continue;
        }
        snprintf(text, capacity, "return { %s = { [%lld] = {} } }\n", def->name,
                 def->first_id + def->count + def->extra);
        file = fopen(path, "wb");
        fputs(text, file);
        fclose(file);
        last_error[0] = 0;
        tables = skies_tables_load_with_mods(&source, NULL, folders, labels, 1);
        snprintf(expect, sizeof(expect), "they are %lld to %lld", def->first_id,
                 def->first_id + def->count + def->extra - 1);
        CHECK(tables == NULL && strstr(last_error, expect) != NULL, "%s: one past the last: %s", def->name,
              last_error);
        skies_tables_free(tables);
        remove(path);
    }
    skies_script_close(L);
    skies_tables_names_free(names);
    free(text);
}

/* How many records an extracted table file writes (its lines that open one). */
static int records_written(const char *text) {
    int n = 0;
    for (const char *p = text; p != NULL && (p = strstr(p, "\n  [")) != NULL; p++) {
        n++;
    }
    return n;
}

static int all_bytes(const unsigned char *p, size_t size, unsigned char value) {
    for (size_t b = 0; b < size; b++) {
        if (p[b] != value) {
            return 0;
        }
    }
    return 1;
}

/*
 * Extra records (skies: mods, docs/new-moves.md part 2): super_moves and super_move_learning
 * take records 26 and 27 after the disc's 26, for a mod's new S-moves. A file sets them as
 * any record (with a description); until one does they are their empty bytes (zeros; a
 * learning pair FF 00, member -1) and the table counts as unchanged. Extraction leaves them
 * out, and key 28 is refused.
 */
static void test_extra_records(void) {
    const SkiesTableDef *moves = skies_tables_find("super_moves"), *learning = skies_tables_find("super_move_learning");
    const unsigned char *disc_moves = records[index_of("super_moves")];
    const unsigned char *disc_learning = records[index_of("super_move_learning")];
    size_t move_size = (size_t)moves->record_size * moves->count;
    SkiesTables *tables;
    char *text;

    CHECK(moves->count == 26 && moves->extra == 2 && moves->extra_empty == NULL, "super_moves: 26 and 2 extra");
    CHECK(learning->count == 26 && learning->extra == 2 && learning->extra_empty != NULL &&
              learning->extra_empty[0] == 0xFF && learning->extra_empty[1] == 0,
          "super_move_learning: 26 and 2 extra, empty FF 00");

    /* Extraction (test_round_trip's) writes the disc's 26 records and says there is room for 2 more. */
    text = read_file("tables/super_moves.lua");
    CHECK(text != NULL && records_written(text) == 26 && strstr(text, "  [26] = {") == NULL,
          "super_moves.lua: %d records", text != NULL ? records_written(text) : -1);
    CHECK(text != NULL && strstr(text, "-- The table takes 2 more records, [26] and [27], for a mod's new ones") != NULL,
          "super_moves.lua says it takes 2 more");
    free(text);
    text = read_file("tables/super_move_learning.lua");
    CHECK(text != NULL && records_written(text) == 26 && strstr(text, "  [26] = {") == NULL,
          "super_move_learning.lua: %d records", text != NULL ? records_written(text) : -1);
    free(text);
    text = read_file("tables/weapons.lua");
    CHECK(text != NULL && strstr(text, "more records") == NULL, "weapons.lua has no extra records");
    free(text);

    /* Unedited, the extra records are their empty bytes and nothing changed. */
    tables = load_patch("return {}\n");
    CHECK(tables != NULL, "an empty patch: %s", last_error);
    if (tables != NULL) {
        int changed = 1;
        const unsigned char *m = skies_tables_records(tables, index_of("super_moves"), &changed);
        CHECK(!changed && memcmp(m, disc_moves, move_size) == 0 && all_bytes(m + move_size, 2u * 48u, 0),
              "super_moves unedited: the disc's, then zeros");
        changed = 1;
        m = skies_tables_records(tables, index_of("super_move_learning"), &changed);
        CHECK(!changed && memcmp(m, disc_learning, 52) == 0 && m[52] == 0xFF && m[53] == 0 && m[54] == 0xFF && m[55] == 0,
              "super_move_learning unedited: the disc's, then FF 00 FF 00");
        CHECK(skies_tables_description(tables, index_of("super_moves"), 0, 26) == NULL, "no extra description");
        skies_tables_free(tables);
    }

    /* An extra learning pair alone changes the table; the disc's pairs stay. */
    tables = load_patch("return { super_move_learning = { [26] = { member = member.aika, moonberries = 99 } } }\n");
    CHECK(tables != NULL, "super_move_learning[26]: %s", last_error);
    if (tables != NULL) {
        int changed = 0;
        const unsigned char *l = skies_tables_records(tables, index_of("super_move_learning"), &changed);
        CHECK(changed, "an extra pair alone changes the table");
        CHECK(memcmp(l, disc_learning, 52) == 0, "the disc's pairs kept");
        CHECK(l[52] == 1 && l[53] == 99 && l[54] == 0xFF && l[55] == 0, "pair 26 is Aika, 99; 27 still empty: %02X %02X %02X %02X",
              l[52], l[53], l[54], l[55]);
        skies_tables_free(tables);
    }

    /* An extra record given its empty bytes is no change. */
    tables = load_patch("return { super_move_learning = { [27] = { member = -1, moonberries = 0 } } }\n");
    CHECK(tables != NULL, "super_move_learning[27] empty: %s", last_error);
    if (tables != NULL) {
        int changed = 1;
        skies_tables_records(tables, index_of("super_move_learning"), &changed);
        CHECK(!changed, "an extra pair set to its empty bytes changes nothing");
        skies_tables_free(tables);
    }

    /* A new S-move with its description. */
    tables = load_patch("return { super_moves = { [26] = { name = \"Made Up\", sp = 30, description = \"A new one\" } } }\n");
    CHECK(tables != NULL, "super_moves[26]: %s", last_error);
    if (tables != NULL) {
        int changed = 0;
        const unsigned char *m = skies_tables_records(tables, index_of("super_moves"), &changed);
        const char *description = skies_tables_description(tables, index_of("super_moves"), 0, 26);
        CHECK(changed && memcmp(m, disc_moves, move_size) == 0, "super_moves changed past the disc's records only");
        CHECK(memcmp(m + move_size, "Made Up\0", 8) == 0 && m[move_size + 25] == 30, "record 26's name and SP");
        CHECK(all_bytes(m + move_size + 8, 17, 0) && all_bytes(m + move_size + 26, 22, 0), "record 26's other bytes zero");
        CHECK(all_bytes(m + move_size + 48, 48, 0), "record 27 still empty");
        CHECK(description != NULL && strcmp(description, "A new one") == 0, "record 26's description: %s",
              description != NULL ? description : "none");
        CHECK(skies_tables_description(tables, index_of("super_moves"), 0, 27) == NULL &&
                  skies_tables_description(tables, index_of("super_moves"), 0, 0) == NULL,
              "the other descriptions kept");
        skies_tables_free(tables);
    }

    /* An extra record's description alone leaves the records as they were. */
    tables = load_patch("return { super_moves = { [27] = { description = \"Words only\" } } }\n");
    CHECK(tables != NULL, "super_moves[27].description: %s", last_error);
    if (tables != NULL) {
        int changed = 1;
        const char *description = skies_tables_description(tables, index_of("super_moves"), 0, 27);
        skies_tables_records(tables, index_of("super_moves"), &changed);
        CHECK(!changed && description != NULL && strcmp(description, "Words only") == 0,
              "record 27's description alone");
        skies_tables_free(tables);
    }

    /* Past the extra records is refused, naming the last. */
    tables = load_patch("return { super_moves = { [28] = {} } }\n");
    CHECK(tables == NULL && strstr(last_error, "no record 28 (they are 0 to 27)") != NULL, "super_moves[28]: %s",
          last_error);
    skies_tables_free(tables);
    tables = load_patch("return { super_move_learning = { [28] = { moonberries = 1 } } }\n");
    CHECK(tables == NULL && strstr(last_error, "no record 28 (they are 0 to 27)") != NULL,
          "super_move_learning[28]: %s", last_error);
    skies_tables_free(tables);

    /* A new enemy move: 16 after the disc's 309, the first where the table's 4 spare bytes
     * are (tables_game.c). `copy_of` starts it from one of the disc's, whatever the order of
     * the file's fields; the disc's own stays. */
    {
        const SkiesTableDef *enemy = skies_tables_find("moves");
        const unsigned char *disc = records[index_of("moves")];
        size_t row = enemy->record_size;
        CHECK(enemy->count == 309 && enemy->extra == 16 && enemy->tail == 4 && moves->tail == 0,
              "moves: 309 and 16 extra, 4 bytes after the last");
        tables = load_patch("return { moves = { [309] = { name = \"Made Up\", copy_of = 67 }, [324] = { targeting = 2 } } }\n");
        CHECK(tables != NULL, "moves[309]: %s", last_error);
        if (tables != NULL) {
            int changed = 0;
            const unsigned char *m = skies_tables_records(tables, index_of("moves"), &changed);
            CHECK(changed && memcmp(m, disc, 309 * row) == 0, "moves changed past the disc's records only");
            CHECK(memcmp(m + 309 * row, "Made Up\0", 8) == 0 && memcmp(m + 309 * row + 20, disc + 67 * row + 20, row - 20) == 0,
                  "move 309 is move 67 with a name of its own");
            CHECK(!all_bytes(m + 309 * row + 20, row - 20, 0), "and move 67 is not all zeros here");
            CHECK(all_bytes(m + 310 * row, 14 * row, 0), "moves 310 to 323 are empty");
            skies_tables_free(tables);
        }
        tables = load_patch("return { moves = { [309] = { copy_of = 309 } } }\n");
        CHECK(tables == NULL && strstr(last_error, "one of the disc's records (0 to 308)") != NULL, "copy_of = 309: %s", last_error);
        skies_tables_free(tables);
        tables = load_patch("return { moves = { [5] = { copy_of = 67 } } }\n");
        CHECK(tables == NULL && strstr(last_error, "copy_of is for the records the disc does not have") != NULL,
              "copy_of on a disc record: %s", last_error);
        skies_tables_free(tables);
        tables = load_patch("return { weapons = { [0] = { copy_of = 1 } } }\n");
        CHECK(tables == NULL && strstr(last_error, "weapons has no field 'copy_of'") != NULL,
              "copy_of in a table without extra records: %s", last_error);
        skies_tables_free(tables);
    }

    /* Verification is about the disc's records: still passes with the extras there. */
    CHECK(skies_tables_verify(&source, root), "verify with extra records: %s", last_error);
}

int main(int argc, char **argv) {
    verbose = argc > 1 && strcmp(argv[1], "-v") == 0;
    skies_script_set_reporter(capture);
    snprintf(root, sizeof(root), "%s", SKIES_TABLES_TEST_OUT);
    make_disc();
    test_round_trip();
    test_patches();
    test_extra_records();
    test_errors();
    test_records();
    test_mods();
    test_mods_reach_last_records();
    if (failures != 0) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("tables tests passed\n");
    return 0;
}
