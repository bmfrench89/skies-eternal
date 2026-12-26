/*
 * The types the generated table schema (tables_generated.h, from config/game_tables.json)
 * is written in. Decision 0025; docs/game-tables.md.
 */

#ifndef SKIES_TABLES_SCHEMA_H
#define SKIES_TABLES_SCHEMA_H

enum {
    SKIES_TABLE_U8,
    SKIES_TABLE_S8,
    SKIES_TABLE_U16,
    SKIES_TABLE_S16,
    SKIES_TABLE_U32,
    SKIES_TABLE_S32,
    SKIES_TABLE_F32,
    SKIES_TABLE_PTR, /* a retail address, kept as a number */
    SKIES_TABLE_TEXT,
    SKIES_TABLE_STRUCT
};

/* Where a table's records are: the executable, a disc file, or found by the caller (a
 * layout only, which extraction, verification and --tables leave out). */
enum { SKIES_TABLE_FROM_DOL, SKIES_TABLE_FROM_FILE, SKIES_TABLE_FROM_RECORDS };

typedef struct SkiesTableConstant {
    const char *name;
    long long value;
} SkiesTableConstant;

/* An enum (one value) or a flag set (bits joined with |). */
typedef struct SkiesTableConstantSet {
    const char *name;
    const SkiesTableConstant *values;
    int count;
    int is_flags;
} SkiesTableConstantSet;

typedef struct SkiesTableField {
    const char *name;
    unsigned int offset;
    int type;
    int text_size;       /* text: its bytes */
    int count;           /* 0: one value; otherwise an array of count */
    int trimmed;         /* arrays: trailing empty entries are left out */
    int trim_value;      /* number arrays: the value an empty entry holds */
    const char *constants; /* the enum, flag set or constant table its values are named from */
    int is_flags;
    int structure;       /* struct: index into skies_table_structs */
    int pad;             /* padding: written only when not all fill */
    int fill;            /* the byte unused space holds: padding left unwritten, and a text's
                            bytes after its NUL (0, or 0xFF in the enemy records) */
} SkiesTableField;

typedef struct SkiesTableStruct {
    const char *name;
    unsigned int size;
    const unsigned char *empty; /* the bytes of an empty entry, or NULL */
    int positional;             /* written as { a, b } */
    const SkiesTableField *fields;
    int field_count;
    int empty_index;            /* the field that holds the entry's position in an empty
                                   entry (an encounter choice's formation), or -1 */
} SkiesTableStruct;

/* A text each record has outside its bytes (a description): a list of big-endian words, one
 * a record from record 0's at `address`, each pointing at the record's text. */
typedef struct SkiesTableText {
    const char *field; /* how the files name it: "description", "ship_description" */
    unsigned int address;
} SkiesTableText;

#define SKIES_TABLE_TEXTS_MAX 2

typedef struct SkiesTableDef {
    const char *name;
    const char *title;
    int source;           /* SKIES_TABLE_FROM_DOL or SKIES_TABLE_FROM_FILE */
    const char *file;     /* the disc file, for SKIES_TABLE_FROM_FILE */
    unsigned int address; /* the retail address, or the offset in the file */
    unsigned int file_size;
    unsigned int record_size;
    unsigned int count;
    const char *key;      /* the constant table its records are keyed by, or NULL (numbers) */
    long long first_id;   /* the key of record 0 */
    const char *names;    /* the constant table its records' names make, or NULL */
    const char *name_field;
    const SkiesTableField *fields;
    int field_count;
    const SkiesTableText *texts; /* its texts outside the records, or NULL */
    int text_count;
    /* skies: mods. Records the disc does not have, after its `count`, for a mod's new ones
     * (keys first_id + count on); extraction and verification leave them out. */
    unsigned int extra;
    unsigned int tail; /* the bytes after its last record that are still its symbol's: the first extra record starts there */
    const unsigned char *extra_empty; /* the bytes of an extra record no file gives, or NULL (zeros) */
} SkiesTableDef;

#endif
