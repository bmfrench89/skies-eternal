/*
 * The game's data tables as Lua: extract, verify, load (tables.h, decision 0025).
 *
 * Every layout comes from tables_generated.h, which tools/tables/tables.py writes from
 * config/game_tables.json; this file knows only how a field of each type is written as
 * Lua and read back. Records are kept as the disc has them (big-endian): the game copies
 * a loaded table into its copy of the executable (or of the file) before the retail data
 * loader converts anything, so a table read here never meets a host layout.
 */

#include "tables.h"
#include "tables_generated.h"
#include "scripting.h"

#include "lauxlib.h"
#include "lua.h"

#include <float.h>
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_GENERATED 16
#define NAME_LENGTH 64

int skies_tables_count(void) { return SKIES_TABLE_FIXED_COUNT; }

const SkiesTableDef *skies_tables_def(int index) {
    return index >= 0 && index < SKIES_TABLE_FIXED_COUNT ? &skies_tables[index] : NULL;
}

const SkiesTableDef *skies_tables_find(const char *name) {
    for (int i = 0; i < SKIES_TABLE_FIXED_COUNT; i++) {
        if (strcmp(skies_tables[i].name, name) == 0) {
            return &skies_tables[i];
        }
    }
    return NULL;
}

const SkiesTableDef *skies_tables_layout(const char *name) {
    for (int i = 0; i < SKIES_TABLE_COUNT; i++) {
        if (strcmp(skies_tables[i].name, name) == 0) {
            return &skies_tables[i];
        }
    }
    return NULL;
}

static int table_index(const SkiesTableDef *table) { return (int)(table - skies_tables); }

/* skies: mods. The records a table holds after loading: the disc's, then its extra records
 * (SkiesTableDef.extra), which the files may set but extraction and verification leave out. */
static unsigned all_records(const SkiesTableDef *table) { return table->count + table->extra; }

/* The disc's records followed by each extra record's empty bytes (extra_empty, or zeros):
 * what the files are applied over and compared with. NULL when `records` is; the caller
 * frees it. */
static unsigned char *with_extras(const SkiesTableDef *table, const unsigned char *records) {
    size_t size = (size_t)table->record_size * table->count;
    unsigned char *all;
    if (records == NULL || (all = malloc(size + (size_t)table->record_size * table->extra)) == NULL) {
        return NULL;
    }
    memcpy(all, records, size);
    for (unsigned r = 0; r < table->extra; r++) {
        unsigned char *p = all + size + (size_t)r * table->record_size;
        if (table->extra_empty != NULL) {
            memcpy(p, table->extra_empty, table->record_size);
        } else {
            memset(p, 0, table->record_size);
        }
    }
    return all;
}

/* --------------------------------------------------------------------------- */
/* Bytes */

static unsigned scalar_width(int type) {
    switch (type) {
    case SKIES_TABLE_U8:
    case SKIES_TABLE_S8:
        return 1;
    case SKIES_TABLE_U16:
    case SKIES_TABLE_S16:
        return 2;
    default:
        return 4;
    }
}

static unsigned entry_width(const SkiesTableField *field) {
    if (field->type == SKIES_TABLE_TEXT) {
        return (unsigned)field->text_size;
    }
    if (field->type == SKIES_TABLE_STRUCT) {
        return skies_table_structs[field->structure].size;
    }
    return scalar_width(field->type);
}

static unsigned field_width(const SkiesTableField *field) {
    return entry_width(field) * (unsigned)(field->count ? field->count : 1);
}

static uint32_t get32(const unsigned char *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static void put32(unsigned char *p, uint32_t v) {
    p[0] = (unsigned char)(v >> 24);
    p[1] = (unsigned char)(v >> 16);
    p[2] = (unsigned char)(v >> 8);
    p[3] = (unsigned char)v;
}

static long long get_int(int type, const unsigned char *p) {
    switch (type) {
    case SKIES_TABLE_U8:
        return p[0];
    case SKIES_TABLE_S8:
        return (signed char)p[0];
    case SKIES_TABLE_U16:
        return (uint16_t)(p[0] << 8 | p[1]);
    case SKIES_TABLE_S16:
        return (int16_t)(uint16_t)(p[0] << 8 | p[1]);
    case SKIES_TABLE_S32:
        return (int32_t)get32(p);
    default:
        return get32(p);
    }
}

static void put_int(int type, unsigned char *p, long long v) {
    switch (scalar_width(type)) {
    case 1:
        p[0] = (unsigned char)v;
        break;
    case 2:
        p[0] = (unsigned char)((unsigned long long)v >> 8);
        p[1] = (unsigned char)v;
        break;
    default:
        put32(p, (uint32_t)v);
        break;
    }
}

static void type_range(int type, long long *low, long long *high) {
    switch (type) {
    case SKIES_TABLE_U8:
        *low = 0, *high = 255;
        break;
    case SKIES_TABLE_S8:
        *low = -128, *high = 127;
        break;
    case SKIES_TABLE_U16:
        *low = 0, *high = 65535;
        break;
    case SKIES_TABLE_S16:
        *low = -32768, *high = 32767;
        break;
    case SKIES_TABLE_S32:
        *low = INT32_MIN, *high = INT32_MAX;
        break;
    default:
        *low = 0, *high = UINT32_MAX;
        break;
    }
}

static const char *type_name(int type) {
    static const char *const names[] = {"u8", "s8", "u16", "s16", "u32", "s32", "f32", "address", "text", "struct"};
    return names[type];
}

static int all_fill(const unsigned char *p, unsigned n, int fill) {
    for (unsigned i = 0; i < n; i++) {
        if (p[i] != (unsigned char)fill) {
            return 0;
        }
    }
    return 1;
}

/* The bytes of an array's empty entry at position `index`: the struct's empty value, with
 * its empty_index field (if any) holding the position. */
static void empty_bytes(const SkiesTableStruct *s, int index, unsigned char *out) {
    memcpy(out, s->empty, s->size);
    if (s->empty_index >= 0) {
        put_int(s->fields[s->empty_index].type, out + s->fields[s->empty_index].offset, index);
    }
}

/* Whether an array's entry at `index` is empty, so a trimmed array leaves it out at its end. */
static int entry_empty(const SkiesTableField *field, const unsigned char *p, int index) {
    if (field->type == SKIES_TABLE_STRUCT) {
        const SkiesTableStruct *s = &skies_table_structs[field->structure];
        unsigned char empty[256];
        if (s->empty == NULL || s->size > sizeof(empty)) {
            return 0;
        }
        empty_bytes(s, index, empty);
        return memcmp(p, empty, s->size) == 0;
    }
    return get_int(field->type, p) == field->trim_value;
}

static void fill_empty(const SkiesTableField *field, unsigned char *p, int index) {
    if (field->type == SKIES_TABLE_STRUCT) {
        empty_bytes(&skies_table_structs[field->structure], index, p);
    } else {
        put_int(field->type, p, field->trim_value);
    }
}

/* --------------------------------------------------------------------------- */
/* Text being written */

typedef struct Text {
    char *data;
    size_t length, capacity;
    int failed;
} Text;

static void add(Text *t, const char *format, ...)
#if defined(__GNUC__) || defined(__clang__)
    __attribute__((format(printf, 2, 3)))
#endif
    ;

static void add(Text *t, const char *format, ...) {
    va_list args;
    int n;
    if (t->failed) {
        return;
    }
    for (;;) {
        size_t room = t->capacity - t->length;
        va_start(args, format);
        n = vsnprintf(t->data ? t->data + t->length : NULL, t->data ? room : 0, format, args);
        va_end(args);
        if (n < 0) {
            t->failed = 1;
            return;
        }
        if (t->data != NULL && (size_t)n < room) {
            t->length += (size_t)n;
            return;
        }
        size_t capacity = t->capacity ? t->capacity * 2 : 4096;
        while (capacity < t->length + (size_t)n + 1) {
            capacity *= 2;
        }
        char *data = realloc(t->data, capacity);
        if (data == NULL) {
            t->failed = 1;
            return;
        }
        t->data = data;
        t->capacity = capacity;
    }
}

static int write_file(const char *path, const Text *t) {
    FILE *file;
    if (t->failed) {
        skies_script_report(SKIES_SCRIPT_ERROR, "out of memory writing %s", path);
        return 0;
    }
    file = fopen(path, "wb");
    if (file == NULL) {
        skies_script_report(SKIES_SCRIPT_ERROR, "cannot write %s", path);
        return 0;
    }
    if (t->length != 0 && fwrite(t->data, 1, t->length, file) != t->length) {
        fclose(file);
        skies_script_report(SKIES_SCRIPT_ERROR, "cannot write %s", path);
        return 0;
    }
    return fclose(file) == 0;
}

/* --------------------------------------------------------------------------- */
/* Constant names */

typedef struct NameEntry {
    char name[NAME_LENGTH];
    long long value;
} NameEntry;

typedef struct NameSet {
    const char *name;
    NameEntry *entries;
    int count, capacity;
} NameSet;

/* The constant tables made from the disc's names (skies_table_generated_constants). */
typedef struct SkiesTableNames {
    NameSet sets[MAX_GENERATED];
    int count;
} Names;

static const SkiesTableConstantSet *static_set(const char *name) {
    for (int i = 0; i < SKIES_TABLE_CONSTANT_SET_COUNT; i++) {
        if (strcmp(skies_table_constant_sets[i].name, name) == 0) {
            return &skies_table_constant_sets[i];
        }
    }
    return NULL;
}

static NameSet *generated_set(Names *names, const char *name) {
    for (int i = 0; i < names->count; i++) {
        if (strcmp(names->sets[i].name, name) == 0) {
            return &names->sets[i];
        }
    }
    return NULL;
}

static void names_free(Names *names) {
    for (int i = 0; i < names->count; i++) {
        free(names->sets[i].entries);
    }
    names->count = 0;
}

static int set_add(NameSet *set, const char *name, long long value) {
    if (set->count == set->capacity) {
        int capacity = set->capacity ? set->capacity * 2 : 64;
        NameEntry *entries = realloc(set->entries, (size_t)capacity * sizeof(*entries));
        if (entries == NULL) {
            return 0;
        }
        set->entries = entries;
        set->capacity = capacity;
    }
    snprintf(set->entries[set->count].name, NAME_LENGTH, "%s", name);
    set->entries[set->count].value = value;
    set->count++;
    return 1;
}

static const SkiesTableField *find_field(const SkiesTableField *fields, int count, const char *name) {
    for (int i = 0; i < count; i++) {
        if (strcmp(fields[i].name, name) == 0) {
            return &fields[i];
        }
    }
    return NULL;
}

/*
 * A record's name as a constant: the game's text in lower case, letters and digits
 * kept, spaces as underscores (skies_script_constant_name). A name more than one
 * record of a constant table carries gets each record's number, as the enemy scripts'
 * extraction numbers moves.call_allies_29, so the two extractions write the same
 * spells and moves.
 */
static int names_build(Names *names, const SkiesTablesSource *source) {
    memset(names, 0, sizeof(*names));
    for (int g = 0; skies_table_generated_constants[g] != NULL && g < MAX_GENERATED; g++) {
        names->sets[names->count++].name = skies_table_generated_constants[g];
    }
    for (int t = 0; t < SKIES_TABLE_FIXED_COUNT; t++) {
        const SkiesTableDef *table = &skies_tables[t];
        const unsigned char *records;
        const SkiesTableField *field;
        NameSet *set;
        if (table->names == NULL) {
            continue;
        }
        set = generated_set(names, table->names);
        field = find_field(table->fields, table->field_count, table->name_field);
        records = source->records(source->context, table);
        if (set == NULL || field == NULL || records == NULL) {
            skies_script_report(SKIES_SCRIPT_ERROR, "%s: cannot read its records for the names", table->name);
            return 0;
        }
        for (unsigned i = 0; i < table->count; i++) {
            const unsigned char *p = records + (size_t)i * table->record_size + field->offset;
            char text[256], name[NAME_LENGTH];
            text[0] = 0;
            if (field->type == SKIES_TABLE_TEXT) {
                int n = field->text_size < (int)sizeof(text) - 1 ? field->text_size : (int)sizeof(text) - 1;
                memcpy(text, p, (size_t)n);
                text[n] = 0;
            } else if (source->text_at != NULL) {
                const char *at = source->text_at(source->context, get32(p));
                if (at != NULL) {
                    snprintf(text, sizeof(text), "%s", at);
                }
            }
            skies_script_constant_name(text, name, sizeof(name));
            if (skies_script_is_keyword(name)) {
                name[0] = 0;
            }
            if (!set_add(set, name, table->first_id + (long long)i)) {
                return 0;
            }
        }
    }
    for (int s = 0; s < names->count; s++) {
        NameSet *set = &names->sets[s];
        char *shared = calloc((size_t)set->count + 1, 1);
        for (int i = 0; i < set->count; i++) {
            for (int j = i + 1; j < set->count && set->entries[i].name[0]; j++) {
                if (strcmp(set->entries[i].name, set->entries[j].name) == 0) {
                    shared[i] = shared[j] = 1;
                }
            }
        }
        for (int i = 0; i < set->count; i++) {
            if (shared[i]) {
                char numbered[NAME_LENGTH];
                snprintf(numbered, sizeof(numbered), "%.50s_%lld", set->entries[i].name, set->entries[i].value);
                memcpy(set->entries[i].name, numbered, sizeof(numbered));
            }
        }
        free(shared);
    }
    return 1;
}

/* The constant naming `value` in `set` (an enum or a generated table), or NULL. */
static const char *constant_for(const Names *names, const char *set, long long value) {
    const SkiesTableConstantSet *fixed = static_set(set);
    if (fixed != NULL) {
        for (int i = 0; i < fixed->count; i++) {
            if (fixed->values[i].value == value) {
                return fixed->values[i].name;
            }
        }
        return NULL;
    }
    for (int s = 0; names != NULL && s < names->count; s++) {
        if (strcmp(names->sets[s].name, set) != 0) {
            continue;
        }
        for (int i = 0; i < names->sets[s].count; i++) {
            if (names->sets[s].entries[i].value == value && names->sets[s].entries[i].name[0]) {
                return names->sets[s].entries[i].name;
            }
        }
    }
    return NULL;
}

/* --------------------------------------------------------------------------- */
/* Writing Lua */

/*
 * A text is written up to its end: its trailing zeros are left out, or, for a text
 * filled with another byte (fill), the NUL and the fill after it when every byte after
 * the NUL is fill. Otherwise every byte is written, and reading it back gives the same
 * bytes (apply_one).
 */
static void emit_text(Text *out, const unsigned char *p, int size, int fill) {
    int n = size;
    if (fill == 0) {
        while (n > 0 && p[n - 1] == 0) {
            n--;
        }
    } else {
        const unsigned char *nul = memchr(p, 0, (size_t)size);
        if (nul != NULL && all_fill(nul + 1, (unsigned)(size - (nul - p) - 1), fill)) {
            n = (int)(nul - p);
        }
    }
    add(out, "\"");
    for (int i = 0; i < n; i++) {
        unsigned char c = p[i];
        if (c == '"' || c == '\\') {
            add(out, "\\%c", c);
        } else if (c >= 0x20 && c < 0x7F) {
            add(out, "%c", c);
        } else {
            add(out, "\\x%02X", c);
        }
    }
    add(out, "\"");
}

static float float_of(uint32_t bits) {
    float f;
    memcpy(&f, &bits, sizeof(f));
    return f;
}

static uint32_t bits_of(float f) {
    uint32_t bits;
    memcpy(&bits, &f, sizeof(bits));
    return bits;
}

/* The shortest decimal that reads back (through a double, as Lua reads it) as the same
 * float; NaNs and infinities as { bits = 0x... }. */
static void emit_float(Text *out, uint32_t bits) {
    float f = float_of(bits);
    char text[64];
    if (isnan(f) || isinf(f)) {
        add(out, "{ bits = 0x%08X }", (unsigned)bits);
        return;
    }
    if (bits == 0x80000000u) {
        add(out, "-0.0");
        return;
    }
    for (int digits = 1; digits <= 17; digits++) {
        snprintf(text, sizeof(text), "%.*g", digits, (double)f);
        if (bits_of((float)strtod(text, NULL)) == bits) {
            break;
        }
    }
    /* A whole number %g writes with an exponent (4e+01) reads better whole (40). */
    if (strchr(text, 'e') != NULL && f == floorf(f) && fabsf(f) < 1e15f) {
        snprintf(text, sizeof(text), "%.0f", (double)f);
    }
    add(out, "%s", text);
}

static void emit_int(Text *out, const Names *names, const SkiesTableField *field, int type, long long value) {
    const char *set = field != NULL ? field->constants : NULL;
    if (set != NULL && field->is_flags) {
        const SkiesTableConstantSet *flags = static_set(set);
        long long rest = value;
        int written = 0;
        if (value == 0 || flags == NULL) {
            add(out, "%lld", value);
            return;
        }
        for (int i = 0; i < flags->count; i++) {
            if ((rest & flags->values[i].value) == flags->values[i].value) {
                add(out, "%s%s.%s", written ? " | " : "", set, flags->values[i].name);
                rest &= ~flags->values[i].value;
                written = 1;
            }
        }
        if (rest != 0) {
            add(out, "%s%lld", written ? " | " : "", rest);
        }
        return;
    }
    if (set != NULL) {
        const char *name = constant_for(names, set, value);
        if (name != NULL) {
            add(out, "%s.%s", set, name);
            return;
        }
    }
    if (type == SKIES_TABLE_PTR) {
        add(out, "0x%08llX", value);
    } else {
        add(out, "%lld", value);
    }
}

static void emit_struct(Text *out, const Names *names, const SkiesTableStruct *s, const unsigned char *p) {
    int written = 0;
    add(out, "{ ");
    for (int i = 0; i < s->field_count; i++) {
        const SkiesTableField *f = &s->fields[i];
        const unsigned char *q = p + f->offset;
        if (f->pad && all_fill(q, field_width(f), f->fill)) {
            continue;
        }
        add(out, "%s", written ? ", " : "");
        if (!s->positional) {
            add(out, "%s = ", f->name);
        }
        if (f->type == SKIES_TABLE_F32) {
            emit_float(out, get32(q));
        } else {
            emit_int(out, names, f, f->type, get_int(f->type, q));
        }
        written = 1;
    }
    add(out, written ? " }" : "}");
}

static void emit_one(Text *out, const Names *names, const SkiesTableField *f, const unsigned char *p) {
    switch (f->type) {
    case SKIES_TABLE_TEXT:
        emit_text(out, p, f->text_size, f->fill);
        break;
    case SKIES_TABLE_STRUCT:
        emit_struct(out, names, &skies_table_structs[f->structure], p);
        break;
    case SKIES_TABLE_F32:
        emit_float(out, get32(p));
        break;
    default:
        emit_int(out, names, f, f->type, get_int(f->type, p));
        break;
    }
}

static void emit_field(Text *out, const Names *names, const SkiesTableField *f, const unsigned char *record,
                       int indent) {
    const unsigned char *p = record + f->offset;
    unsigned width = entry_width(f);
    int n;

    if (f->pad && all_fill(p, field_width(f), f->fill)) {
        return;
    }
    add(out, "%*s%s = ", indent, "", f->name);
    if (f->count == 0) {
        emit_one(out, names, f, p);
        add(out, ",\n");
        return;
    }
    n = f->count;
    if (f->trimmed) {
        while (n > 0 && entry_empty(f, p + (size_t)(n - 1) * width, n - 1)) {
            n--;
        }
    }
    if (n == 0) {
        add(out, "{},\n");
        return;
    }
    if (f->type == SKIES_TABLE_STRUCT && !skies_table_structs[f->structure].positional) {
        /* One entry a line. */
        add(out, "{\n");
        for (int i = 0; i < n; i++) {
            add(out, "%*s", indent + 2, "");
            emit_one(out, names, f, p + (size_t)i * width);
            add(out, ",\n");
        }
        add(out, "%*s},\n", indent, "");
        return;
    }
    {
        int per_line = f->type == SKIES_TABLE_STRUCT ? 8 : 10;
        int lines = n > per_line;
        if (lines) {
            add(out, "{\n%*s", indent + 2, "");
        } else {
            add(out, "{ ");
        }
        for (int i = 0; i < n; i++) {
            if (i > 0) {
                if (lines && i % per_line == 0) {
                    add(out, ",\n%*s", indent + 2, "");
                } else {
                    add(out, ", ");
                }
            }
            emit_one(out, names, f, p + (size_t)i * width);
        }
        if (lines) {
            add(out, ",\n%*s},\n", indent, "");
        } else {
            add(out, " },\n");
        }
    }
}

static void emit_key(Text *out, const Names *names, const SkiesTableDef *table, unsigned record) {
    if (table->key != NULL) {
        long long id = table->first_id + (long long)record;
        const char *name = constant_for(names, table->key, id);
        if (name != NULL) {
            add(out, "[%s.%s]", table->key, name);
        } else {
            add(out, "[%lld]", id);
        }
    } else {
        add(out, "[%u]", record);
    }
}

/* The disc's text `t` of a record (NULL when the source cannot read it, or for an extra
 * record, which the disc does not have). The text is the source's, valid until its next
 * text_at. */
static const char *disc_description(const SkiesTablesSource *source, const SkiesTableDef *table, int t,
                                    unsigned record) {
    const unsigned char *word;
    if (t >= table->text_count || source->bytes_at == NULL || record >= table->count) {
        return NULL;
    }
    word = source->bytes_at(source->context, table->texts[t].address + 4u * record, 4);
    return word != NULL ? source->text_at(source->context, get32(word)) : NULL;
}

static int write_table(const char *root, const Names *names, const SkiesTablesSource *source,
                       const SkiesTableDef *table, const unsigned char *records) {
    Text out = {0};
    char path[1200];
    int ok;

    add(&out, "-- %s (%s): %u records, from your disc by --extract-tables (tables version %d).\n", table->title,
        table->name, table->count, SKIES_TABLES_VERSION);
    add(&out, "-- What each field means is in the port's docs/modding/tables.md. A record or field left out of a\n"
              "-- file keeps the disc's value; a new extraction replaces this file.\n");
    if (table->extra > 0) { /* skies: mods. Its extra records, which the disc does not have. */
        long long first = (table->key != NULL ? table->first_id : 0) + (long long)table->count;
        if (table->extra == 1) {
            add(&out, "-- The table takes 1 more record, [%lld], for a mod's new one; the disc has none.\n", first);
        } else {
            add(&out, "-- The table takes %u more records, [%lld] %s [%lld], for a mod's new ones; the disc has none.\n",
                table->extra, first, table->extra == 2 ? "and" : "to", first + (long long)table->extra - 1);
        }
    }
    add(&out, "return {\n%s = {\n", table->name);
    for (unsigned r = 0; r < table->count; r++) {
        const unsigned char *record = records + (size_t)r * table->record_size;
        add(&out, "  ");
        emit_key(&out, names, table, r);
        add(&out, " = {\n");
        for (int f = 0; f < table->field_count; f++) {
            emit_field(&out, names, &table->fields[f], record, 4);
        }
        for (int t = 0; t < table->text_count; t++) {
            const char *text = disc_description(source, table, t, r);
            if (text != NULL) {
                add(&out, "    %s = ", table->texts[t].field);
                emit_text(&out, (const unsigned char *)text, (int)strlen(text), 0);
                add(&out, ",\n");
            }
        }
        add(&out, "  },\n");
    }
    add(&out, "},\n}\n");
    snprintf(path, sizeof(path), "%s/tables/%s.lua", root, table->name);
    ok = write_file(path, &out);
    free(out.data);
    return ok;
}

static int write_names(const char *root, const NameSet *set) {
    Text out = {0};
    char path[1200];
    int ok;

    add(&out, "-- %s: the names your disc gives these records, for the tables and scripts to name them by.\n",
        set->name);
    add(&out, "-- Written by --extract-tables (tables version %d); a new extraction replaces it.\nreturn {\n",
        SKIES_TABLES_VERSION);
    for (int i = 0; i < set->count; i++) {
        if (set->entries[i].name[0]) {
            add(&out, "  %s = %lld,\n", set->entries[i].name, set->entries[i].value);
        }
    }
    add(&out, "}\n");
    snprintf(path, sizeof(path), "%s/names/%s.lua", root, set->name);
    ok = write_file(path, &out);
    free(out.data);
    return ok;
}

/* --------------------------------------------------------------------------- */
/* Reading Lua */

typedef struct Apply {
    unsigned char *buffers[SKIES_TABLE_FIXED_COUNT];
    char **descriptions[SKIES_TABLE_FIXED_COUNT][SKIES_TABLE_TEXTS_MAX]; /* a record's text from the files */
    const char *file;
    char where[256];
} Apply;

static int distance(const char *a, const char *b) {
    size_t la = strlen(a), lb = strlen(b);
    int row[NAME_LENGTH + 1];
    if (lb > NAME_LENGTH) {
        return 99;
    }
    for (size_t j = 0; j <= lb; j++) {
        row[j] = (int)j;
    }
    for (size_t i = 1; i <= la; i++) {
        int previous = row[0];
        row[0] = (int)i;
        for (size_t j = 1; j <= lb; j++) {
            int here = row[j];
            int best = previous + (a[i - 1] != b[j - 1]);
            if (row[j] + 1 < best) {
                best = row[j] + 1;
            }
            if (row[j - 1] + 1 < best) {
                best = row[j - 1] + 1;
            }
            row[j] = best;
            previous = here;
        }
    }
    return row[lb];
}

static const char *closest_field(const SkiesTableField *fields, int count, const char *name) {
    const char *best = NULL;
    int score = (int)strlen(name) / 3 + 2;
    for (int i = 0; i < count; i++) {
        int d = distance(name, fields[i].name);
        if (d <= score) {
            best = fields[i].name;
            score = d - 1;
        }
    }
    return best;
}

static const char *closest_table(const char *name) {
    const char *best = NULL;
    int score = (int)strlen(name) / 3 + 2;
    for (int i = 0; i < SKIES_TABLE_FIXED_COUNT; i++) {
        int d = distance(name, skies_tables[i].name);
        if (d <= score) {
            best = skies_tables[i].name;
            score = d - 1;
        }
    }
    return best;
}

static int fail(lua_State *L, Apply *apply, const char *format, ...) {
    char message[512];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    if (apply->file == NULL || apply->file[0] == 0) {
        return luaL_error(L, "%s: %s", apply->where, message);
    }
    return luaL_error(L, "%s: %s: %s", apply->file, apply->where, message);
}

/* Pushes a where[] suffix; returns the old length to restore. */
static size_t where_push(Apply *apply, const char *format, ...) {
    size_t length = strlen(apply->where);
    va_list args;
    va_start(args, format);
    vsnprintf(apply->where + length, sizeof(apply->where) - length, format, args);
    va_end(args);
    return length;
}

static void apply_scalar(lua_State *L, Apply *apply, const SkiesTableField *f, unsigned char *p, int index) {
    index = lua_absindex(L, index);
    if (f->type == SKIES_TABLE_F32) {
        if (lua_istable(L, index)) {
            lua_Integer bits;
            int is_integer;
            lua_getfield(L, index, "bits");
            bits = lua_tointegerx(L, -1, &is_integer);
            lua_pop(L, 1);
            if (!is_integer || bits < 0 || bits > (lua_Integer)UINT32_MAX) {
                fail(L, apply, "a float is a number or { bits = <its 32 bits> }");
            }
            put32(p, (uint32_t)bits);
            return;
        }
        if (lua_type(L, index) != LUA_TNUMBER) {
            fail(L, apply, "%s is not a number", luaL_typename(L, index));
        }
        {
            double d = lua_tonumber(L, index);
            if (isfinite(d) && fabs(d) > FLT_MAX) {
                fail(L, apply, "%g does not fit a float", d);
            }
            put32(p, bits_of((float)d));
        }
        return;
    }
    {
        int is_integer;
        long long low, high;
        lua_Integer value = lua_tointegerx(L, index, &is_integer);
        if (lua_type(L, index) != LUA_TNUMBER) {
            fail(L, apply, "a number, not a %s", luaL_typename(L, index));
        }
        if (!is_integer) {
            fail(L, apply, "%s is not a whole number", lua_tostring(L, index));
        }
        type_range(f->type, &low, &high);
        if (value < low || value > high) {
            fail(L, apply, "%lld does not fit %s %s (%lld to %lld)", (long long)value,
                 f->type == SKIES_TABLE_U8 || f->type == SKIES_TABLE_U16 || f->type == SKIES_TABLE_U32 ? "a" : "an",
                 type_name(f->type), low, high);
        }
        put_int(f->type, p, value);
    }
}

static void apply_struct(lua_State *L, Apply *apply, const SkiesTableStruct *s, unsigned char *p, int index) {
    index = lua_absindex(L, index);
    if (!lua_istable(L, index)) {
        fail(L, apply, "a %s is a table, not a %s", s->name, luaL_typename(L, index));
    }
    lua_pushnil(L);
    while (lua_next(L, index) != 0) {
        const SkiesTableField *f = NULL;
        size_t length;
        if (s->positional) {
            int is_integer;
            lua_Integer k = lua_tointegerx(L, -2, &is_integer);
            if (!is_integer || lua_type(L, -2) != LUA_TNUMBER || k < 1 || k > s->field_count) {
                fail(L, apply, "a %s is a list of %d numbers", s->name, s->field_count);
            }
            f = &s->fields[k - 1];
        } else {
            const char *name;
            if (lua_type(L, -2) != LUA_TSTRING) {
                fail(L, apply, "a %s's fields are named", s->name);
            }
            name = lua_tostring(L, -2);
            f = find_field(s->fields, s->field_count, name);
            if (f == NULL) {
                const char *best = closest_field(s->fields, s->field_count, name);
                fail(L, apply, "a %s has no field '%s'%s%s%s", s->name, name, best ? " (closest: " : "",
                     best ? best : "", best ? ")" : "");
            }
        }
        length = where_push(apply, ".%s", f->name);
        apply_scalar(L, apply, f, p + f->offset, -1);
        apply->where[length] = 0;
        lua_pop(L, 1);
    }
}

static void apply_one(lua_State *L, Apply *apply, const SkiesTableField *f, unsigned char *p, int index) {
    index = lua_absindex(L, index);
    if (f->type == SKIES_TABLE_TEXT) {
        size_t length;
        const char *text;
        if (lua_type(L, index) != LUA_TSTRING) {
            fail(L, apply, "a text is a string, not a %s", luaL_typename(L, index));
        }
        text = lua_tolstring(L, index, &length);
        if (length > (size_t)f->text_size) {
            fail(L, apply, "%u bytes do not fit its %d", (unsigned)length, f->text_size);
        }
        memset(p, f->fill, (size_t)f->text_size);
        memcpy(p, text, length);
        if (f->fill != 0 && length < (size_t)f->text_size) {
            p[length] = 0; /* a text filled with another byte ends at a NUL (emit_text) */
        }
    } else if (f->type == SKIES_TABLE_STRUCT) {
        apply_struct(L, apply, &skies_table_structs[f->structure], p, index);
    } else {
        apply_scalar(L, apply, f, p, index);
    }
}

static void apply_field(lua_State *L, Apply *apply, const SkiesTableField *f, unsigned char *p, int index) {
    unsigned width = entry_width(f);
    index = lua_absindex(L, index);
    if (f->count == 0) {
        apply_one(L, apply, f, p, index);
        return;
    }
    if (!lua_istable(L, index)) {
        fail(L, apply, "a list of up to %d, not a %s", f->count, luaL_typename(L, index));
    }
    if (f->trimmed) {
        lua_Integer n = (lua_Integer)lua_rawlen(L, index), keys = 0;
        lua_pushnil(L);
        while (lua_next(L, index) != 0) {
            int is_integer;
            lua_Integer k = lua_tointegerx(L, -2, &is_integer);
            lua_pop(L, 1);
            if (!is_integer || lua_type(L, -1) != LUA_TNUMBER || k < 1 || k > n) {
                fail(L, apply, "a list (its missing entries at the end are empty), with no gaps or names");
            }
            keys++;
        }
        if (keys != n) {
            fail(L, apply, "a list with no gaps");
        }
        if (n > f->count) {
            fail(L, apply, "%lld entries, but it holds %d", (long long)n, f->count);
        }
        for (lua_Integer i = 0; i < f->count; i++) {
            unsigned char *q = p + (size_t)i * width;
            if (i < n) {
                size_t length = where_push(apply, "[%lld]", (long long)i + 1);
                lua_rawgeti(L, index, i + 1);
                apply_one(L, apply, f, q, -1);
                lua_pop(L, 1);
                apply->where[length] = 0;
            } else {
                fill_empty(f, q, (int)i);
            }
        }
        return;
    }
    lua_pushnil(L);
    while (lua_next(L, index) != 0) {
        int is_integer;
        lua_Integer k = lua_tointegerx(L, -2, &is_integer);
        size_t length;
        if (!is_integer || lua_type(L, -2) != LUA_TNUMBER || k < 1 || k > f->count) {
            fail(L, apply, "a list of %d, or entries [1] to [%d]", f->count, f->count);
        }
        length = where_push(apply, "[%lld]", (long long)k);
        apply_one(L, apply, f, p + (size_t)(k - 1) * width, -1);
        apply->where[length] = 0;
        lua_pop(L, 1);
    }
}

/* A record's description (the value at the top): kept as the files give it, and written
 * where the disc's text is when the executable loads (skies_tables_description). */
static void apply_description(lua_State *L, Apply *apply, const SkiesTableDef *table, int which,
                              const unsigned char *record) {
    int t = table_index(table);
    size_t length;
    const char *text;
    char **list;
    unsigned r;
    if (t < 0 || t >= SKIES_TABLE_FIXED_COUNT || apply->buffers[t] == NULL) {
        fail(L, apply, "a description is set in a tables file");
    }
    if (lua_type(L, -1) != LUA_TSTRING) {
        fail(L, apply, "%s is a string, not a %s", table->texts[which].field, luaL_typename(L, -1));
    }
    text = lua_tolstring(L, -1, &length);
    if (memchr(text, 0, length) != NULL) {
        fail(L, apply, "a description cannot hold a NUL (\\0)");
    }
    if (apply->descriptions[t][which] == NULL) {
        apply->descriptions[t][which] = calloc(all_records(table), sizeof(char *));
    }
    list = apply->descriptions[t][which];
    r = (unsigned)((size_t)(record - apply->buffers[t]) / table->record_size);
    if (list == NULL || (list[r] = realloc(list[r], length + 1)) == NULL) {
        fail(L, apply, "out of memory");
    }
    memcpy(list[r], text, length + 1);
}

/* skies: mods. An extra record may start as a copy of one of the disc's (`copy_of` = its key),
 * so a mod need not know what every field of the disc's record says; the fields the file
 * names then change the copy. The value is at the top of the stack. */
static void copy_record(lua_State *L, Apply *apply, const SkiesTableDef *table, unsigned char *record) {
    int t = table_index(table), is_integer;
    long long first = table->key != NULL ? table->first_id : 0;
    lua_Integer key = lua_tointegerx(L, -1, &is_integer);
    unsigned char *records = t >= 0 && t < SKIES_TABLE_FIXED_COUNT ? apply->buffers[t] : NULL;
    if (records == NULL || record < records + (size_t)table->count * table->record_size) {
        fail(L, apply, "copy_of is for the records the disc does not have (this table has %u)", table->extra);
    }
    if (!is_integer || lua_type(L, -1) != LUA_TNUMBER || key < first || key >= first + (long long)table->count) {
        fail(L, apply, "copy_of is the key of one of the disc's records (%lld to %lld)", first,
             first + (long long)table->count - 1);
    }
    memcpy(record, records + (size_t)(key - first) * table->record_size, table->record_size);
}

static void apply_record(lua_State *L, Apply *apply, const SkiesTableDef *table, unsigned char *record, int index) {
    index = lua_absindex(L, index);
    if (!lua_istable(L, index)) {
        fail(L, apply, "a record is a table of fields, not a %s", luaL_typename(L, index));
    }
    if (table->extra > 0) {
        lua_getfield(L, index, "copy_of"); /* first, whatever the order of the file's fields */
        if (!lua_isnil(L, -1)) {
            copy_record(L, apply, table, record);
        }
        lua_pop(L, 1);
    }
    lua_pushnil(L);
    while (lua_next(L, index) != 0) {
        const SkiesTableField *f;
        const char *name;
        size_t length;
        if (lua_type(L, -2) != LUA_TSTRING) {
            fail(L, apply, "a record's fields are named (field = value)");
        }
        name = lua_tostring(L, -2);
        if (table->extra > 0 && strcmp(name, "copy_of") == 0) {
            lua_pop(L, 1);
            continue;
        }
        {
            int which = 0;
            while (which < table->text_count && strcmp(name, table->texts[which].field) != 0) {
                which++;
            }
            if (which < table->text_count) {
                apply_description(L, apply, table, which, record);
                lua_pop(L, 1);
                continue;
            }
        }
        f = find_field(table->fields, table->field_count, name);
        if (f == NULL) {
            const char *best = closest_field(table->fields, table->field_count, name);
            fail(L, apply, "%s has no field '%s'%s%s%s", table->name, name, best ? " (closest: " : "",
                 best ? best : "", best ? ")" : "");
        }
        length = where_push(apply, ".%s", f->name);
        apply_field(L, apply, f, record + f->offset, -1);
        apply->where[length] = 0;
        lua_pop(L, 1);
    }
}

static void apply_table(lua_State *L, Apply *apply, const SkiesTableDef *table, int index) {
    unsigned char *records = apply->buffers[table_index(table)];
    index = lua_absindex(L, index);
    snprintf(apply->where, sizeof(apply->where), "%s", table->name);
    if (!lua_istable(L, index)) {
        fail(L, apply, "a table of records ([key] = { ... }), not a %s", luaL_typename(L, index));
    }
    lua_pushnil(L);
    while (lua_next(L, index) != 0) {
        int is_integer;
        lua_Integer key = lua_tointegerx(L, -2, &is_integer);
        long long first = table->key != NULL ? table->first_id : 0;
        if (!is_integer || lua_type(L, -2) != LUA_TNUMBER) {
            fail(L, apply, "records are keyed by %s%s (a number), not by a %s", table->key ? table->key : "number",
                 table->key ? ".<name>" : "", luaL_typename(L, -2));
        }
        if (key < first || key >= first + (long long)all_records(table)) {
            fail(L, apply, "no record %lld (they are %lld to %lld)", (long long)key, first,
                 first + (long long)all_records(table) - 1);
        }
        snprintf(apply->where, sizeof(apply->where), "%s[%lld]", table->name, (long long)key);
        apply_record(L, apply, table, records + (size_t)(key - first) * table->record_size, -1);
        lua_pop(L, 1);
    }
}

/* apply(context, result): writes what a file returned into the buffers. */
static int apply_result(lua_State *L) {
    Apply *apply = lua_touserdata(L, 1);
    snprintf(apply->where, sizeof(apply->where), "the file");
    if (!lua_istable(L, 2)) {
        fail(L, apply, "a tables file returns { <table> = { [key] = { field = value } } }");
    }
    lua_pushnil(L);
    while (lua_next(L, 2) != 0) {
        const SkiesTableDef *table;
        if (lua_type(L, -2) != LUA_TSTRING) {
            fail(L, apply, "the tables it returns are named (weapons = { ... })");
        }
        table = skies_tables_find(lua_tostring(L, -2));
        if (table == NULL) {
            const char *best = closest_table(lua_tostring(L, -2));
            fail(L, apply, "no table '%s'%s%s%s", lua_tostring(L, -2), best ? " (closest: " : "", best ? best : "",
                 best ? ")" : "");
        }
        apply_table(L, apply, table, -1);
        lua_pop(L, 1);
    }
    return 0;
}

/* --------------------------------------------------------------------------- */
/* Loading a folder */

static void install_constants(lua_State *L, const char *root) {
    for (int i = 0; i < SKIES_TABLE_CONSTANT_SET_COUNT; i++) {
        const SkiesTableConstantSet *set = &skies_table_constant_sets[i];
        SkiesScriptConstant constants[128];
        int n = set->count < 128 ? set->count : 128;
        for (int k = 0; k < n; k++) {
            constants[k].name = set->values[k].name;
            constants[k].value = set->values[k].value;
        }
        skies_script_set_constants(L, set->name, constants, n);
    }
    for (int g = 0; skies_table_generated_constants[g] != NULL; g++) {
        const char *set = skies_table_generated_constants[g];
        char path[1200], name[128];
        FILE *probe;
        skies_script_set_constants(L, set, NULL, 0);
        if (root == NULL) {
            continue;
        }
        snprintf(path, sizeof(path), "%s/names/%s.lua", root, set);
        snprintf(name, sizeof(name), "names/%s.lua", set);
        probe = fopen(path, "rb");
        if (probe != NULL) {
            fclose(probe);
            skies_script_load_constants(L, set, path, name);
        }
    }
}

typedef struct Folder {
    lua_State *L;
    Apply *apply;
    const char *prefix; /* how messages name the folder: "tables", "mods/<mod>/tables" */
    int files, failed;
} Folder;

static void load_one(void *context, const char *path, const char *relative) {
    Folder *folder = context;
    lua_State *L = folder->L;
    char name[600];
    snprintf(name, sizeof(name), "%s/%s", folder->prefix, relative);
    folder->files++;
    if (!skies_script_compile_file(L, path, name)) {
        folder->failed++;
        return;
    }
    if (!skies_script_call(L, 0, 1)) {
        skies_script_report(SKIES_SCRIPT_ERROR, "%s", lua_tostring(L, -1));
        lua_pop(L, 1);
        folder->failed++;
        return;
    }
    folder->apply->file = name;
    lua_pushcfunction(L, apply_result);
    lua_insert(L, -2);
    lua_pushlightuserdata(L, folder->apply);
    lua_insert(L, -2);
    if (!skies_script_call(L, 2, 0)) {
        skies_script_report(SKIES_SCRIPT_ERROR, "%s", lua_tostring(L, -1));
        lua_pop(L, 1);
        folder->failed++;
    }
}

/* Applies every file under <root>/tables to the buffers. */
static int load_folder(const char *root, Apply *apply) {
    char tables[1200];
    lua_State *L = skies_script_open(root);
    Folder folder = {L, apply, "tables", 0, 0};
    if (L == NULL) {
        skies_script_report(SKIES_SCRIPT_ERROR, "Lua could not start");
        return 0;
    }
    install_constants(L, root);
    snprintf(tables, sizeof(tables), "%s/tables", root);
    if (!skies_script_list_files(tables, ".lua", load_one, &folder) || folder.files == 0) {
        skies_script_report(SKIES_SCRIPT_ERROR, "no tables in %s: run the game once with --extract-tables %s", tables,
                            root);
        skies_script_close(L);
        return 0;
    }
    skies_script_close(L);
    return folder.failed == 0;
}

static void free_descriptions(char **list, unsigned count) {
    if (list != NULL) {
        for (unsigned r = 0; r < count; r++) {
            free(list[r]);
        }
        free(list);
    }
}

static void free_buffers(Apply *apply) {
    for (int i = 0; i < SKIES_TABLE_FIXED_COUNT; i++) {
        free(apply->buffers[i]);
        apply->buffers[i] = NULL;
        for (int t = 0; t < SKIES_TABLE_TEXTS_MAX; t++) {
            free_descriptions(apply->descriptions[i][t], all_records(&skies_tables[i]));
            apply->descriptions[i][t] = NULL;
        }
    }
}

/* The buffers the files write into: each table's disc records, then its extra records. */
static int copy_records(const SkiesTablesSource *source, Apply *apply) {
    memset(apply, 0, sizeof(*apply));
    for (int i = 0; i < SKIES_TABLE_FIXED_COUNT; i++) {
        const SkiesTableDef *table = &skies_tables[i];
        const unsigned char *records = source->records(source->context, table);
        if (records == NULL) {
            skies_script_report(SKIES_SCRIPT_ERROR, "%s: cannot read its records from the disc", table->name);
            free_buffers(apply);
            return 0;
        }
        apply->buffers[i] = with_extras(table, records);
        if (apply->buffers[i] == NULL) {
            free_buffers(apply);
            return 0;
        }
    }
    return 1;
}

/* --------------------------------------------------------------------------- */
/* Verifying */

/* Flips every byte the files carry: all but padding that is all fill (which is not written). */
static void scramble_fields(const SkiesTableField *fields, int count, unsigned char *record) {
    for (int i = 0; i < count; i++) {
        const SkiesTableField *f = &fields[i];
        unsigned char *p = record + f->offset;
        unsigned width = field_width(f);
        if (f->pad && all_fill(p, width, f->fill)) {
            continue;
        }
        if (f->type == SKIES_TABLE_STRUCT) {
            const SkiesTableStruct *s = &skies_table_structs[f->structure];
            for (int e = 0; e < (f->count ? f->count : 1); e++) {
                scramble_fields(s->fields, s->field_count, p + (size_t)e * s->size);
            }
            continue;
        }
        for (unsigned b = 0; b < width; b++) {
            p[b] ^= 0x5A;
        }
    }
}

/* The field holding byte `offset` of a record, for messages. */
static const char *field_at(const SkiesTableDef *table, unsigned offset) {
    for (int i = 0; i < table->field_count; i++) {
        const SkiesTableField *f = &table->fields[i];
        if (offset >= f->offset && offset < f->offset + field_width(f)) {
            return f->name;
        }
    }
    return "?";
}

int skies_tables_verify(const SkiesTablesSource *source, const char *root) {
    Apply apply;
    int failed = 0;

    if (!copy_records(source, &apply)) {
        return 0;
    }
    for (int i = 0; i < SKIES_TABLE_FIXED_COUNT; i++) {
        const SkiesTableDef *table = &skies_tables[i];
        for (unsigned r = 0; r < table->count; r++) { /* the disc's records: it has no extra ones */
            scramble_fields(table->fields, table->field_count, apply.buffers[i] + (size_t)r * table->record_size);
        }
    }
    if (!load_folder(root, &apply)) {
        free_buffers(&apply);
        return 0;
    }
    for (int i = 0; i < SKIES_TABLE_FIXED_COUNT; i++) {
        const SkiesTableDef *table = &skies_tables[i];
        const unsigned char *disc = source->records(source->context, table);
        size_t size = (size_t)table->record_size * table->count;
        for (size_t b = 0; b < size; b++) {
            if (apply.buffers[i][b] != disc[b]) {
                unsigned record = (unsigned)(b / table->record_size), offset = (unsigned)(b % table->record_size);
                skies_script_report(SKIES_SCRIPT_ERROR,
                                    "%s: record %u, byte +0x%X (%s): the files do not give back the disc's value",
                                    table->name, record, offset, field_at(table, offset));
                failed++;
                break;
            }
        }
        for (int t = 0; t < table->text_count; t++) {
            for (unsigned r = 0; r < table->count; r++) {
                const char *disc_text = disc_description(source, table, t, r);
                const char *file_text = apply.descriptions[i][t] != NULL ? apply.descriptions[i][t][r] : NULL;
                if (disc_text != NULL && (file_text == NULL || strcmp(disc_text, file_text) != 0)) {
                    skies_script_report(SKIES_SCRIPT_ERROR, "%s: record %u: the files %s the disc's %s", table->name, r,
                                        file_text == NULL ? "do not give" : "do not give back", table->texts[t].field);
                    failed++;
                    break;
                }
            }
        }
    }
    free_buffers(&apply);
    if (failed == 0) {
        skies_script_report(SKIES_SCRIPT_INFO, "%s: all %d tables come back byte for byte from the files", root,
                            SKIES_TABLE_FIXED_COUNT);
    }
    return failed == 0;
}

/* --------------------------------------------------------------------------- */
/* Extracting */

int skies_tables_extract(const SkiesTablesSource *source, const char *root) {
    Names names;
    char folder[1200];
    int ok = 1;

    if (!names_build(&names, source)) {
        names_free(&names);
        return 0;
    }
    snprintf(folder, sizeof(folder), "%s/names", root);
    ok = skies_script_make_folders(folder);
    snprintf(folder, sizeof(folder), "%s/tables", root);
    ok = ok && skies_script_make_folders(folder);
    if (!ok) {
        skies_script_report(SKIES_SCRIPT_ERROR, "cannot make the folders under %s", root);
        names_free(&names);
        return 0;
    }
    for (int s = 0; s < names.count; s++) {
        ok = write_names(root, &names.sets[s]) && ok;
    }
    for (int i = 0; i < SKIES_TABLE_FIXED_COUNT; i++) {
        const unsigned char *records = source->records(source->context, &skies_tables[i]);
        if (records == NULL) {
            skies_script_report(SKIES_SCRIPT_ERROR, "%s: cannot read its records from the disc", skies_tables[i].name);
            ok = 0;
            continue;
        }
        ok = write_table(root, &names, source, &skies_tables[i], records) && ok;
    }
    names_free(&names);
    if (!ok) {
        return 0;
    }
    skies_script_report(SKIES_SCRIPT_INFO, "wrote %d tables to %s/tables", SKIES_TABLE_FIXED_COUNT, root);
    return skies_tables_verify(source, root);
}

/* --------------------------------------------------------------------------- */
/* Loading */

struct SkiesTables {
    unsigned char *buffers[SKIES_TABLE_FIXED_COUNT];
    int changed[SKIES_TABLE_FIXED_COUNT];
    char **descriptions[SKIES_TABLE_FIXED_COUNT][SKIES_TABLE_TEXTS_MAX]; /* only the texts that differ */
};

/* The constant tables made from the disc's names, as extraction would write them, for
 * files that load without an extracted names/ (the mods' tables). */
static int install_source_names(lua_State *L, const SkiesTablesSource *source) {
    Names names;
    if (!names_build(&names, source)) {
        return 0;
    }
    for (int i = 0; i < names.count; i++) {
        const NameSet *set = &names.sets[i];
        SkiesScriptConstant *constants = calloc((size_t)(set->count > 0 ? set->count : 1), sizeof(*constants));
        if (constants == NULL) {
            names_free(&names);
            return 0;
        }
        for (int k = 0; k < set->count; k++) {
            constants[k].name = set->entries[k].name;
            constants[k].value = set->entries[k].value;
        }
        skies_script_set_constants(L, set->name, constants, set->count);
        free(constants);
    }
    names_free(&names);
    return 1;
}

/* Applies each mod's tables/ folder, in order, after whatever is in the buffers. */
static int load_mod_folders(const SkiesTablesSource *source, const char *root, const char *const *folders,
                            const char *const *labels, int count, Apply *apply) {
    lua_State *L = skies_script_open(NULL);
    int failed = 0;
    if (L == NULL) {
        skies_script_report(SKIES_SCRIPT_ERROR, "Lua could not start");
        return 0;
    }
    install_constants(L, root);
    if (root == NULL && !install_source_names(L, source)) {
        skies_script_report(SKIES_SCRIPT_ERROR, "the disc's names could not be read for the mods' tables");
        skies_script_close(L);
        return 0;
    }
    for (int m = 0; m < count; m++) {
        char prefix[300];
        Folder folder = {L, apply, prefix, 0, 0};
        snprintf(prefix, sizeof(prefix), "%s", labels[m]);
        if (!skies_script_list_files(folders[m], ".lua", load_one, &folder)) {
            continue;
        }
        skies_script_report(SKIES_SCRIPT_INFO, "%s: %d table files", labels[m], folder.files);
        failed += folder.failed;
    }
    skies_script_close(L);
    return failed == 0;
}

SkiesTables *skies_tables_load(const SkiesTablesSource *source, const char *root) {
    return skies_tables_load_with_mods(source, root, NULL, NULL, 0);
}

SkiesTables *skies_tables_load_with_mods(const SkiesTablesSource *source, const char *root,
                                         const char *const *folders, const char *const *labels, int count) {
    Apply apply;
    SkiesTables *tables;
    int changed = 0;

    if (!copy_records(source, &apply)) {
        return NULL;
    }
    if (root != NULL && !load_folder(root, &apply)) {
        free_buffers(&apply);
        return NULL;
    }
    if (count > 0 && !load_mod_folders(source, root, folders, labels, count, &apply)) {
        free_buffers(&apply);
        return NULL;
    }
    tables = calloc(1, sizeof(*tables));
    if (tables == NULL) {
        free_buffers(&apply);
        return NULL;
    }
    for (int i = 0; i < SKIES_TABLE_FIXED_COUNT; i++) {
        const SkiesTableDef *table = &skies_tables[i];
        unsigned char *disc = with_extras(table, source->records(source->context, table));
        int texts = 0;
        tables->buffers[i] = apply.buffers[i];
        tables->changed[i] =
            disc == NULL || memcmp(apply.buffers[i], disc, (size_t)table->record_size * all_records(table)) != 0;
        free(disc);
        for (int t = 0; t < SKIES_TABLE_TEXTS_MAX; t++) {
            char **list = tables->descriptions[i][t] = apply.descriptions[i][t];
            for (unsigned r = 0; list != NULL && r < all_records(table); r++) {
                const char *disc_text = disc_description(source, table, t, r);
                if (list[r] != NULL && disc_text != NULL && strcmp(disc_text, list[r]) == 0) {
                    free(list[r]);
                    list[r] = NULL;
                }
                texts += list[r] != NULL;
            }
        }
        if (tables->changed[i] || texts > 0) {
            if (texts > 0) {
                skies_script_report(SKIES_SCRIPT_INFO, "%s: the files change it (%d descriptions)", table->name, texts);
            } else {
                skies_script_report(SKIES_SCRIPT_INFO, "%s: the files change it", table->name);
            }
            changed++;
        }
    }
    skies_script_report(SKIES_SCRIPT_INFO, "%s%s%s: %d of %d tables changed from the disc's",
                        root != NULL ? root : "", root != NULL ? "/tables" : "the mods' tables",
                        root != NULL && count > 0 ? " and the mods'" : "", changed, SKIES_TABLE_FIXED_COUNT);
    return tables;
}

const unsigned char *skies_tables_records(const SkiesTables *tables, int index, int *changed) {
    if (tables == NULL || index < 0 || index >= SKIES_TABLE_FIXED_COUNT) {
        return NULL;
    }
    if (changed != NULL) {
        *changed = tables->changed[index];
    }
    return tables->buffers[index];
}

void skies_tables_free(SkiesTables *tables) {
    if (tables == NULL) {
        return;
    }
    for (int i = 0; i < SKIES_TABLE_FIXED_COUNT; i++) {
        free(tables->buffers[i]);
        for (int t = 0; t < SKIES_TABLE_TEXTS_MAX; t++) {
            free_descriptions(tables->descriptions[i][t], all_records(&skies_tables[i]));
        }
    }
    free(tables);
}

const char *skies_tables_description(const SkiesTables *tables, int index, int text, unsigned record) {
    if (tables == NULL || index < 0 || index >= SKIES_TABLE_FIXED_COUNT || text < 0 || text >= SKIES_TABLE_TEXTS_MAX ||
        tables->descriptions[index][text] == NULL || record >= all_records(&skies_tables[index])) {
        return NULL;
    }
    return tables->descriptions[index][text][record];
}

/* --------------------------------------------------------------------------- */
/* One record at a time */

SkiesTableNames *skies_tables_names_from_source(const SkiesTablesSource *source) {
    Names *names = malloc(sizeof(*names));
    if (names == NULL) {
        return NULL;
    }
    if (!names_build(names, source)) {
        names_free(names);
        free(names);
        return NULL;
    }
    return names;
}

SkiesTableNames *skies_tables_names_from_folder(const char *root) {
    Names *names = calloc(1, sizeof(*names));
    lua_State *L = skies_script_open(NULL);
    if (names == NULL || L == NULL) {
        free(names);
        skies_script_close(L);
        return NULL;
    }
    for (int g = 0; skies_table_generated_constants[g] != NULL && g < MAX_GENERATED; g++) {
        NameSet *set = &names->sets[names->count++];
        char path[1200], name[128];
        FILE *probe;
        set->name = skies_table_generated_constants[g];
        snprintf(path, sizeof(path), "%s/names/%s.lua", root, set->name);
        snprintf(name, sizeof(name), "names/%s.lua", set->name);
        probe = fopen(path, "rb");
        if (probe == NULL) {
            continue;
        }
        fclose(probe);
        if (!skies_script_compile_file(L, path, name) || !skies_script_call(L, 0, 1) || !lua_istable(L, -1)) {
            if (lua_isstring(L, -1)) {
                skies_script_report(SKIES_SCRIPT_ERROR, "%s", lua_tostring(L, -1));
            }
            lua_settop(L, 0);
            continue;
        }
        lua_pushnil(L);
        while (lua_next(L, -2) != 0) {
            if (lua_type(L, -2) == LUA_TSTRING && lua_isinteger(L, -1)) {
                set_add(set, lua_tostring(L, -2), lua_tointeger(L, -1));
            }
            lua_pop(L, 1);
        }
        lua_settop(L, 0);
    }
    skies_script_close(L);
    return names;
}

void skies_tables_names_free(SkiesTableNames *names) {
    if (names != NULL) {
        names_free(names);
        free(names);
    }
}

void skies_tables_install_constants(lua_State *L, const char *root) { install_constants(L, root); }

int skies_tables_names_write(const SkiesTableNames *names, const char *set, const char *root) {
    for (int i = 0; names != NULL && i < names->count; i++) {
        if (strcmp(names->sets[i].name, set) == 0) {
            return write_names(root, &names->sets[i]);
        }
    }
    return 0;
}

char *skies_tables_record_to_lua(const SkiesTableDef *def, const unsigned char *record, const SkiesTableNames *names,
                                 int indent) {
    Text out = {0};
    for (int f = 0; f < def->field_count; f++) {
        emit_field(&out, names, &def->fields[f], record, indent);
    }
    if (out.failed) {
        free(out.data);
        return NULL;
    }
    if (out.data == NULL) {
        out.data = calloc(1, 1);
    }
    return out.data;
}

typedef struct RecordApply {
    Apply apply;
    const SkiesTableDef *def;
    unsigned char *record;
} RecordApply;

static int apply_one_record(lua_State *L) {
    RecordApply *r = lua_touserdata(L, 1);
    apply_record(L, &r->apply, r->def, r->record, 2);
    return 0;
}

int skies_tables_record_apply(lua_State *L, int index, const SkiesTableDef *def, unsigned char *record, char *error,
                              size_t size) {
    RecordApply *r = calloc(1, sizeof(*r));
    int ok;
    if (r == NULL) {
        snprintf(error, size, "out of memory");
        return 0;
    }
    index = lua_absindex(L, index);
    r->apply.file = "";
    snprintf(r->apply.where, sizeof(r->apply.where), "%s", def->name);
    r->def = def;
    r->record = record;
    lua_pushcfunction(L, apply_one_record);
    lua_pushlightuserdata(L, r);
    lua_pushvalue(L, index);
    ok = skies_script_call(L, 2, 0);
    if (!ok) {
        snprintf(error, size, "%s", lua_tostring(L, -1));
        lua_pop(L, 1);
    }
    free(r);
    return ok;
}

void skies_tables_record_scramble(const SkiesTableDef *def, unsigned char *record) {
    scramble_fields(def->fields, def->field_count, record);
}
