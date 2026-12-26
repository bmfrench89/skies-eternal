/*
 * Field scripts (.sct) as Lua: the decoder, the decompiler, the compiler and the normal-form
 * checker (decision 0024, docs/field-scripts.md, docs/modding/field-scripts.md).
 *
 * A converted script is a Lua file in a subset this module compiles back to the bytecode
 * the game's interpreter runs, so the game keeps its interpreter and its timing. The
 * conversion of a disc script is proven by compiling its Lua back and comparing both in a
 * normal form (fs_normal_form): every instruction the entries reach, in address order,
 * with jump targets as instruction numbers and strings and messages by content. Equal
 * normal forms mean the interpreter does the same on every path.
 *
 * Nothing here needs the game, aurora or Lua: the opcode table (which handler, so which
 * operand layout and Lua name, each opcode has) comes from the caller, who reads it from
 * the player's main.dol and src/features/scripting/field_api_generated.h. The units-only
 * preset builds it with its tests (tests/scripting).
 *
 * Every file is big-endian, as on the disc (after AKLZ). Single-threaded.
 */

#ifndef SKIES_FIELD_SCRIPT_H
#define SKIES_FIELD_SCRIPT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The disc's 0x10A opcodes and the port's own after them (SKIES_SCRIPT_OPCODES,
 * src/game/include/script_data.h: 0x10A is party_learn, 0x10B object_shown, 0x10C
 * player_push). */
#define FS_OPCODES 0x10D

/* The handlers the language spells as syntax (field_api.py SPECIALS). */
enum {
    FS_SPECIAL_NONE,
    FS_SPECIAL_IF,
    FS_SPECIAL_SWITCH,
    FS_SPECIAL_GOTO,
    FS_SPECIAL_CALL,
    FS_SPECIAL_RETURN,
    FS_SPECIAL_FRAME,
    FS_SPECIAL_LATER,
    FS_SPECIAL_SET_VAR,
    FS_SPECIAL_SET_BYTE,
    FS_SPECIAL_SET_TABLE
};

/* One opcode: its handler's Lua name, operand layout (script_data.c), one type letter per
 * layout character (field_api_generated.h) and special. name NULL: a handler the table
 * does not know, which no converted script may use. */
typedef struct FsOp {
    const char *name;
    const char *layout;
    const char *types;
    int special;
} FsOp;

typedef struct FsTable {
    FsOp op[FS_OPCODES];
} FsTable;

/* A growable buffer of bytes or text. */
typedef struct FsBuffer {
    char *data;
    size_t length;
    size_t capacity;
} FsBuffer;

void fs_buffer_free(FsBuffer *b);
void fs_buffer_add(FsBuffer *b, const void *data, size_t length);
void fs_buffer_printf(FsBuffer *b, const char *format, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 2, 3)))
#endif
    ;

/*
 * String constants (`files.<ident>`): the file and resource names the scripts pass to
 * their commands, by a Lua name made from the string. The extraction builds one set for
 * all of a disc's scripts and writes it as names/files.lua; the compiler resolves through
 * it, and fails on a name it does not hold.
 */
typedef struct FsStrings {
    char **ident;
    char **value;
    size_t count;
    size_t capacity;
} FsStrings;

void fs_strings_free(FsStrings *s);
/* The Lua name of `value`, adding it (with a fresh name) when it is new. NULL when the
 * string is not a name (it holds characters other than letters, digits, '_' and '.'). */
const char *fs_strings_intern(FsStrings *s, const char *value);
/* Adds a known pair; 0 when `ident` is taken. */
int fs_strings_add(FsStrings *s, const char *ident, const char *value);
const char *fs_strings_value(const FsStrings *s, const char *ident);
const char *fs_strings_ident(const FsStrings *s, const char *value);

/*
 * A script's text table: its messages (the frames entries name, `text.<key>` in the Lua),
 * and the other text its commands take inline (print_text). Bytes are the game's (ASCII,
 * Shift-JIS, the box's backslash codes), without the NUL.
 */
typedef struct FsMessage {
    char *key;        /* the Lua key */
    char *name;       /* the entry's name; NULL for inline text, which has no entry */
    uint8_t *text;
    size_t length;
    uint32_t *frame;  /* the opcode-9 frame's words before 0x1D */
    size_t frame_words;
    int inline_text;  /* text a command takes inline (S, T), not a message frame */
} FsMessage;

typedef struct FsMessages {
    FsMessage *items;
    size_t count;
    size_t capacity;
} FsMessages;

void fs_messages_free(FsMessages *m);
FsMessage *fs_messages_add(FsMessages *m, const char *key, const char *name, const uint8_t *text, size_t length,
                           const uint32_t *frame, size_t frame_words);
FsMessage *fs_messages_find(const FsMessages *m, const char *key);
/*
 * A message's speaker: text that starts \h(《Name》) (the brackets in Shift-JIS, a space in
 * the name as byte 0x7F) splits into the name (with spaces) and the rest. fs_speaker_split
 * returns where the rest starts, or 0 when the text has no such speaker (or one this cannot
 * give back exactly); fs_speaker_join puts them together again.
 */
size_t fs_speaker_split(const uint8_t *text, size_t length, char *speaker, size_t size);
void fs_speaker_join(const char *speaker, const uint8_t *rest, size_t length, FsBuffer *out);

/* The default frame: one float token, 1.0 (every message on the disc has it). */
extern const uint32_t fs_default_frame[2];

/* ------------------------------------------------------------------------- */
/* The decoder */

typedef struct FsOperand {
    char kind;      /* X W J S T R N C; L a broadcast's list count; F an opcode-9 frame's words */
    uint8_t valid;  /* J, R: the target is in the body; S, T: the string ends in the file */
    uint8_t sentinel; /* X: one word with no 0x1D (FLT_MAX, FLT_MIN, 0x7FFFFFFF, 0x7FFFFFFE) */
    uint32_t at;    /* the operand's first word */
    uint32_t value; /* W N C L: the word; J R S T: the target's file offset */
    uint32_t raw;   /* J R S T: the word itself */
    uint32_t words; /* X, F: words before the 0x1D (1 for a sentinel) */
} FsOperand;

typedef struct FsIns {
    uint32_t at;      /* the first word (the chain marker, when there is one) */
    uint32_t opat;    /* the opcode word */
    uint32_t end;     /* after the last word the handler steps over */
    uint32_t text;    /* a message frame's text */
    uint32_t payload; /* register_payload: its instruction's offset, or 0 */
    uint32_t first;   /* operands: [first, first + count) of FsScript.operands */
    uint32_t count;
    uint16_t opcode;
    uint8_t marker;   /* carries 0xD: the next command starts on the same tick */
    uint8_t swapped;  /* a little-endian opcode word, swapped in place by the interpreter */
    uint8_t falls;    /* flow goes on to `end` */
    uint8_t message;  /* an opcode-9 frame followed by text, not code */
    uint8_t inner;    /* a register_payload's instruction */
} FsIns;

typedef struct FsEntry {
    char name[17];
    uint32_t offset; /* in the file */
    uint32_t flags;  /* the offset word's low two bits */
} FsEntry;

typedef struct FsScript {
    const FsTable *table;
    uint8_t *data;
    uint32_t length;
    uint32_t body;
    uint16_t date[4];
    FsEntry *entries;
    uint32_t entry_count;
    FsIns *ins;          /* sorted by `at` once decoded */
    size_t ins_count;
    size_t ins_capacity;
    FsOperand *operands;
    size_t operand_count;
    size_t operand_capacity;
    unsigned problems;   /* flows that could not be followed (see `problem`) */
    char problem[256];   /* the first */
} FsScript;

/* Decodes a whole script (a copy of `data` is kept). Returns 0 when the header or entry
 * table does not fit (`problem` says why); otherwise 1, with `problems` counting flows the
 * game would trip over, as script_data.c logs them. */
int fs_decode(FsScript *s, const FsTable *table, const uint8_t *data, uint32_t length);
void fs_free(FsScript *s);
/* The instruction starting at `at`, or NULL. */
const FsIns *fs_ins_at(const FsScript *s, uint32_t at);
uint32_t fs_word(const FsScript *s, uint32_t at);

/*
 * The normal form (above), as text with one line per entry and instruction. Two scripts
 * play alike when their normal forms are equal; fs_compare names the first line that
 * differs.
 */
void fs_normal_form(const FsScript *s, FsBuffer *out);
/* 1 when equal; otherwise 0 with `difference` saying where (both lines). */
int fs_compare(const FsScript *a, const FsScript *b, char *difference, size_t size);

/* ------------------------------------------------------------------------- */
/* Lua */

typedef struct FsDecompiled {
    FsBuffer lua;        /* events/<script>.lua */
    FsMessages messages; /* its text table */
    unsigned raw;        /* expressions written as rpn{...} */
    unsigned unstructured; /* conditional jumps left as `if not (E) then goto L end` */
} FsDecompiled;

/*
 * Decompiles a decoded script into Lua and its text table, adding the strings it passes
 * to `strings`. `script` is the script's name (me013a), used in the header comment and the
 * text table's require. Returns 1, or 0 with `error` saying why it cannot be converted
 * (an instruction it cannot spell; such a script keeps the disc's bytes).
 */
int fs_decompile(const FsScript *s, const char *script, FsStrings *strings, FsDecompiled *out, char *error,
                 size_t size);
void fs_decompiled_free(FsDecompiled *d);

/* Writes a text table as Lua source (`return { key = { ... }, ... }`). */
void fs_messages_write(const FsMessages *m, const char *script, FsBuffer *out);

/*
 * Compiles a script's Lua with its text table into a script file (big-endian, as
 * field_script_load takes it). `name` is used in messages (name:line). Returns 1, or 0
 * with `error` saying what and where.
 */
int fs_compile(const FsTable *table, const FsStrings *strings, const FsMessages *messages, const char *source,
               size_t length, const char *name, FsBuffer *out, char *error, size_t size);

#ifdef __cplusplus
}
#endif

#endif
