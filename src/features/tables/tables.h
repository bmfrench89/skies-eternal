/*
 * The game's data tables as Lua (decision 0025, docs/game-tables.md): the item, spell,
 * move, shop, crew, discovery, ship and growth tables, every field named by
 * config/game_tables.json (through tables_generated.h).
 *
 * Extracting writes, under a folder:
 *
 *   names/<constants>.lua   the constant tables made from the disc's own names (items,
 *                           spells, moves, super_moves, crew, shops, discoveries,
 *                           enemy_ships), `return { name = number, ... }`
 *   tables/<table>.lua      one file per table, `return { <table> = { [key] = { field =
 *                           value, ... }, ... } }`
 *
 * Loading reads every file under tables/ (in sorted order) and writes what each says over
 * the disc's records: a record or field a file leaves out keeps what was there, so a file
 * may hold a whole table or one field. Values are numbers, the constants the schema
 * names (member.vyse, element.red, who.aika | who.fina) and the generated ones
 * (items.cutlass); texts are Lua strings, with \xNN for bytes that are not plain ASCII.
 * The proof that a folder says everything a table holds (verify): every byte of the
 * disc's records the files carry is scrambled, the files applied, and the result must
 * be the disc's bytes again.
 *
 * Nothing here needs the game or aurora (the units-only preset builds it with its tests,
 * tests/tables); the game supplies the disc's records through SkiesTablesSource
 * (tables_game.c). Game thread only.
 */

#ifndef SKIES_TABLES_H
#define SKIES_TABLES_H

#include "scripting.h"
#include "tables_schema.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The version written into extracted files; a change to what a file says raises it. */
#define SKIES_TABLES_VERSION 2

typedef struct SkiesTablesSource {
    /* The table's records as on the disc (big-endian), record_size * count bytes; NULL
     * when they cannot be read. */
    const unsigned char *(*records)(void *context, const SkiesTableDef *table);
    /* The NUL-terminated text at a retail address (what a pointer field points at), or
     * NULL. Used for names (the shops' titles, the discoveries' names) and descriptions. */
    const char *(*text_at)(void *context, unsigned int address);
    void *context;
    /* `size` bytes of the executable at a retail address, or NULL: the description lists
     * (a table's `descriptions`). NULL here leaves descriptions out. */
    const unsigned char *(*bytes_at)(void *context, unsigned int address, unsigned int size);
} SkiesTablesSource;

/* The schema (tables_generated.h). */
int skies_tables_count(void);
const SkiesTableDef *skies_tables_def(int index);
const SkiesTableDef *skies_tables_find(const char *name);

/* Writes <root>/names and <root>/tables from the disc's records, then verifies them.
 * Returns 1 when every table was written and verified. */
int skies_tables_extract(const SkiesTablesSource *source, const char *root);

/* Checks that the files under <root> carry every byte of every table (above). Returns 1
 * when every table comes back as the disc has it. */
int skies_tables_verify(const SkiesTablesSource *source, const char *root);

/* Loads <root>/tables over the disc's records. NULL (with the error reported) when a
 * file cannot be read or says something the tables cannot hold. */
typedef struct SkiesTables SkiesTables;
SkiesTables *skies_tables_load(const SkiesTablesSource *source, const char *root);
/* The same, then each of `folders` (a mod's tables/ folder; one that is missing is
 * skipped) in order, a later one over an earlier one; `labels` name them in messages
 * ("mods/hard_mode/tables"). `root` may be NULL: the disc's records alone, and the
 * generated constants (items.x, enemy_ships.x) made from the disc's names. */
SkiesTables *skies_tables_load_with_mods(const SkiesTablesSource *source, const char *root,
                                         const char *const *folders, const char *const *labels, int count);
/* A table's records after loading (big-endian, as on the disc), and whether any byte
 * differs from the disc's. The records are count + extra (skies: mods): after the disc's,
 * the table's extra records, which are their empty bytes (extra_empty, or zeros) until a
 * file gives them. */
const unsigned char *skies_tables_records(const SkiesTables *tables, int index, int *changed);
/* A record's text `text` (the table's texts[text], its description) as the files set it, or
 * NULL where they keep the disc's (or the table has none); an extra record's too. Written
 * into the executable by skies_tables_apply_dol. */
const char *skies_tables_description(const SkiesTables *tables, int index, int text, unsigned record);
void skies_tables_free(SkiesTables *tables);

/*
 * One record at a time, for records the caller finds itself (the enemy records in the
 * battle files): any layout the schema has, including those whose source is "records".
 */

/* A table or layout by name, including the layouts skies_tables_find leaves out. */
const SkiesTableDef *skies_tables_layout(const char *name);

/* The constant tables made from the disc's names (items, moves, ...), for writing
 * references as names: from the disc (as extraction makes them) or from a folder's
 * names/ (as extraction wrote them). NULL on failure, reported. */
typedef struct SkiesTableNames SkiesTableNames;
SkiesTableNames *skies_tables_names_from_source(const SkiesTablesSource *source);
SkiesTableNames *skies_tables_names_from_folder(const char *root);
void skies_tables_names_free(SkiesTableNames *names);
/* Writes one constant table of `names` ("items") as <root>/names/<set>.lua, as extraction
 * writes it. Returns 0 when it has no such table or the file cannot be written. */
int skies_tables_names_write(const SkiesTableNames *names, const char *set, const char *root);
/* The disc's records, for the game's callers (tables_game.c; not in units-only builds). */
const SkiesTablesSource *skies_tables_game_source(void);

/* Adds the schema's enums and flag sets (member, element, stat, who, ...) and the
 * generated constant tables from <root>/names to a state, as --tables does; a names
 * file that is missing leaves its table empty. `root` may be NULL (no names). */
void skies_tables_install_constants(lua_State *L, const char *root);

/* The record's fields as Lua, one `field = value,` line each (arrays and structs as
 * extraction writes them), indented by `indent` spaces; padding that is all fill is left
 * out. `names` may be NULL (references come out as numbers). The caller frees it. */
char *skies_tables_record_to_lua(const SkiesTableDef *def, const unsigned char *record, const SkiesTableNames *names,
                                 int indent);

/* Applies the Lua table at `index` (field = value, the fields it leaves out kept) over a
 * big-endian record, as strictly as --tables does. Returns 1, or 0 with the reason in
 * `error`; on failure the record may be partly written, so apply to a copy. */
int skies_tables_record_apply(lua_State *L, int index, const SkiesTableDef *def, unsigned char *record, char *error,
                              size_t size);

/* Flips every byte of the record that skies_tables_record_to_lua writes, for the
 * byte-for-byte check: scramble a copy, apply the Lua, compare with the original. */
void skies_tables_record_scramble(const SkiesTableDef *def, unsigned char *record);

#ifdef __cplusplus
}
#endif

#endif
