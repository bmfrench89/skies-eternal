#ifndef SKIES_REGION_DOL_H
#define SKIES_REGION_DOL_H

/*
 * Playing from another region's disc (decision 0047): the maps tools/region/dolmap.py
 * generates from config/regions/<id>.json, and the loader that builds a US-layout DOL
 * from that disc's DOL with one (region_dol.c).
 */

#include <stddef.h>
#include <stdint.h>

/* A string from the disc's string table (english.sot), written at a US address. */
typedef struct SkiesRegionString {
    uint32_t address;
    uint16_t table;  /* index into SkiesRegionMap.tables */
    uint16_t index;  /* the string's index in that table */
    uint8_t newlines; /* the table writes its newlines as a backslash and an n: give it newlines */
} SkiesRegionString;

typedef struct SkiesRegionMap {
    const char *id;           /* the disc's game id, e.g. GEAP8P */
    const char *dol_sha1;     /* the disc's DOL */
    const char *header_sha1;  /* and its header, which says where its sections are */
    const char *result_sha1;  /* the US-layout initialized data the recipe builds from it */
    const char *sot;          /* the string table's path on that disc */
    const uint32_t (*sections)[2];  /* US initialized sections: address, size */
    uint32_t section_count;
    const uint32_t (*runs)[3];      /* US address, other address, length */
    uint32_t run_count;
    const uint32_t (*segments)[3];  /* other address, US address, length; sorted */
    uint32_t segment_count;
    const uint32_t *keep;           /* US addresses of words not translated; sorted */
    uint32_t keep_count;
    const char *const *tables;
    uint32_t table_count;
    const SkiesRegionString *strings;
    uint32_t string_count;
    const uint32_t (*pointers)[2];  /* US address, US pointer value */
    uint32_t pointer_count;
} SkiesRegionMap;

extern const SkiesRegionMap skies_region_maps[];
extern const uint32_t skies_region_map_count;

/* The map for a DOL with this SHA-1 (40 lowercase hex digits), or NULL. */
const SkiesRegionMap *skies_region_map_for(const char *dol_sha1);
/* The map for a DOL with this header: the disc's, or the disc's with changes to what its
 * sections hold, as a fan translation makes them (decision 0058); or NULL. */
const SkiesRegionMap *skies_region_map_like(const char *header_sha1);

/* A DOL laid out as the US one, its initialized data built from `dol` (the disc's)
 * with `map`, or NULL after logging why. When `dol` or the disc's string table is a changed
 * one, says so and goes on: a string then keeps to the room it has. The caller frees it. `sha1_hex` computes the
 * SHA-1 of a buffer as retail_data.c does. */
uint8_t *skies_region_build_dol(const SkiesRegionMap *map, const uint8_t *dol, uint32_t dol_size,
                                uint32_t *out_size, void (*sha1_hex)(const uint8_t *, size_t, char[41]));

/* A whole <language>.sot file in memory. */
typedef struct SkiesStringTable {
    const uint8_t *data;
    size_t size;
} SkiesStringTable;

/* String `index` of the file's table named `name`: its bytes (without the NUL) and length, or
 * NULL. */
const uint8_t *skies_region_table_string(const SkiesStringTable *sot, const char *name, uint32_t index,
                                         uint32_t *length);

/* Turns each backslash and n of `text` into a newline, in place; returns the new length. The
 * string tables write newlines as the field scripts do, and the menus draw real ones. */
uint32_t skies_region_unescape_newlines(uint8_t *text, uint32_t length);

/*
 * The Japanese executable's text over the US one (decision 0048): a map
 * tools/region/textmap.py generates from config/regions/GEAJ8P-text.json, which
 * region_text.c applies to the US DOL's data before it loads.
 */
typedef struct SkiesTextMap {
    const char *id;            /* the text's disc, GEAJ8P */
    const char *dol_sha1;      /* its DOL */
    const char *us_dol_sha1;   /* the US DOL it applies to */
    const char *result_sha1;   /* the patched US data sections, then the extension block */
    uint32_t extension_base;   /* guest address of the extension block */
    uint32_t extension_size;
    const uint32_t (*runs)[4]; /* US address, its address, length, bytes to clear after */
    uint32_t run_count;
    const uint32_t (*extension)[3]; /* extension address, its address, length */
    uint32_t extension_count;
    const uint32_t (*pointers)[2];  /* US address of a pointer word, its new value */
    uint32_t pointer_count;
    const uint32_t (*code)[2];      /* US address the code reads, extension address; sorted */
    uint32_t code_count;
} SkiesTextMap;

extern const SkiesTextMap skies_text_maps[];
extern const uint32_t skies_text_map_count;

/* Applies the text map for `id` (the disc's game id) to `us_dol` in place, reading the text
 * from `dol`, that disc's DOL, and fills the extension block. 0 after logging why (the DOLs
 * are not the map's, or the result is not the one the map was checked with); `us_dol` is
 * then unchanged. */
int skies_region_text_apply(const char *id, uint8_t *us_dol, uint32_t us_size, const uint8_t *dol, uint32_t dol_size,
                            void (*sha1_hex)(const uint8_t *, size_t, char[41]));

/* A text of the strings map whose English code prints with arguments. */
typedef struct SkiesStringsFormat {
    uint32_t text;
    const char *conversions; /* the English one's, in order: "%s%d" */
} SkiesStringsFormat;

/*
 * French, German and Spanish over the US executable's text (decision 0049): a map
 * tools/region/langmap.py generates (config/regions/GEAP8P-strings.json), which says which
 * string of the European disc's tables each US string is.
 */
typedef struct SkiesStringsResult {
    const char *code;         /* fr, es, de: in the order of the pieces' language number */
    const char *file;         /* the language's string tables on the disc */
    const char *over_us;      /* SHA-1 of the data sections and the extension block, over the US DOL */
    const char *over_rebuilt; /* and over the one rebuilt from the European disc (decision 0047) */
} SkiesStringsResult;

#define SKIES_TEXT_NEWLINES 1   /* a text's flag: its newlines are written as a backslash and an n */
#define SKIES_TEXT_NO_PADDING 2 /* a text's flag: without the spaces that end it */
#define SKIES_TEXT_IN_EXECUTABLE 0xFFFF /* a text's table: the European DOL itself, in pieces */

typedef struct SkiesStringsMap {
    const char *id;            /* the strings' disc, GEAP8P */
    const char *dol_sha1;      /* its DOL */
    const char *header_sha1;   /* and that DOL's header */
    const char *us_dol_sha1;   /* the US DOL it applies to */
    uint32_t extension_base;   /* guest address of the extension block */
    const SkiesStringsResult *results;
    uint32_t result_count;
    const char *const *tables;
    const uint16_t (*texts)[3];    /* table, index, SKIES_TEXT_* flags */
    uint32_t text_count;
    const uint32_t (*pieces)[4];   /* text, language, address in the European DOL, length */
    uint32_t piece_count;
    const uint32_t (*strings)[3];  /* US address, bytes it may use, text; sorted */
    uint32_t string_count;
    const uint32_t (*pointers)[2]; /* US address of a pointer word, text */
    uint32_t pointer_count;
    const SkiesStringsFormat *formats; /* the texts with printf conversions; sorted */
    uint32_t format_count;
    const uint16_t *longest;       /* each text's longest translation on the disc, in bytes */
    const char *english_sha1;      /* the disc's english.sot, to know a changed one */
} SkiesStringsMap;

extern const SkiesStringsMap skies_strings_maps[];
extern const uint32_t skies_strings_map_count;

/* The file of disc `id` that holds language `code`'s string tables ("french.sot"; "english.sot"
 * for "en"), or "". */
const char *skies_region_strings_file(const char *id, const char *code);

/* Applies the strings map of disc `id` in language `code` to `us_dol` in place, with that
 * disc's DOL (`dol`) and the language's tables (`sot`), and fills the extension block.
 * `rebuilt` says `us_dol` is the one skies_region_build_dol made. 0 after logging why;
 * `us_dol` is then unchanged. "en" is for a disc whose English was replaced (decision 0058): 0
 * without a word when its english.sot is the retail one. */
int skies_region_strings_apply(const char *id, const char *code, uint8_t *us_dol, uint32_t us_size, int rebuilt,
                               const uint8_t *dol, uint32_t dol_size, const SkiesStringTable *sot,
                               void (*sha1_hex)(const uint8_t *, size_t, char[41]));

/*
 * A language mod's text over the US DOL (decision 0058), by the strings map of disc `id`,
 * which needs none of that disc: `text` gives a string of its tables by table name and index
 * ("Executable" and the US address for one the tables do not hold), or NULL to leave it in
 * English. Every string ends up in the text page's bytes (text_page.h). A translation whose
 * printf conversions are not the English string's is left out, and one too long for its place
 * is cut, each with a line in the log naming `what`. 0 after logging why; `us_dol` is then
 * unchanged.
 */
typedef const uint8_t *(*SkiesStringsLookup)(const char *table, long index, size_t *length);
int skies_region_strings_apply_mod(const char *id, const char *what, uint8_t *us_dol, uint32_t us_size, int rebuilt,
                                   SkiesStringsLookup text, void (*sha1_hex)(const uint8_t *, size_t, char[41]));

/* A text of the strings map: its table and index (as `text` above is asked for them), its
 * English, the bytes a translation may take, and another language's text when it is asked for. */
typedef struct SkiesStringsText {
    const char *table;
    long index;
    const uint8_t *english;
    uint32_t english_length, limit;
    const uint8_t *other; /* NULL without */
    uint32_t other_length;
    int drawn_as_it_is; /* a % in it converts nothing */
} SkiesStringsText;

/* Another language of disc `id`: its code, that disc's main.dol and the language's tables. */
typedef struct SkiesStringsOther {
    const char *code;
    const uint8_t *dol;
    uint32_t dol_size;
    const SkiesStringTable *sot;
} SkiesStringsOther;

/* Calls `visit` with each text of disc `id`'s strings map, the English from the US-layout
 * `us_dol` before any language was put in; with `other` (or NULL), that language's too. For
 * the translators' tools (language_tools.c). 0 when there is no map or a DOL is not its. */
int skies_region_strings_each(const char *id, const uint8_t *us_dol, uint32_t us_size, const SkiesStringsOther *other,
                              void (*visit)(void *context, const SkiesStringsText *string), void *context);
/* Whether a translation of `string` takes the arguments the English does (%s, %d). */
int skies_region_strings_convert_alike(const SkiesStringsText *string, const uint8_t *text, uint32_t length);

/* The extension block once applied: its guest base and size, and its bytes (NULL before). */
#define SKIES_TEXT_EXTENSION_BASE 0x80360000u /* tools/region/textmap.py's EXTENSION_BASE: past the US image */
extern uint32_t skies_text_extension_base;
extern uint32_t skies_text_extension_size;
extern uint8_t *skies_text_extension;

/* The extension address of the text at US address `address` that the code reads directly
 * and the map moved, or 0. */
uint32_t skies_text_moved(uint32_t address);

/* Whether another language's text was applied. */
int skies_text_applied(void);
/* Whether it is text nobody checked: a language mod's, or a changed disc's (decision 0058). */
int skies_text_unchecked(void);

/* skies: mods. Appends a text (and its NUL) to the extension block, before the retail data
 * loads; returns its guest address, or 0 when memory ran out (region_text.c). */
uint32_t skies_text_extension_append(const char *text, uint32_t length);

#endif
