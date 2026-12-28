/*
 * The field scripts as Lua in the game (decision 0024, docs/modding/field-scripts.md):
 * extraction from the player's disc, the check of what was written, and the hook in
 * field_script_load that runs a script's Lua in place of the disc's bytecode.
 *
 * The opcode table is the retail descriptor table script_opcode_table (filled from the
 * player's main.dol at startup), each handler named by its row of
 * config/field_script_api.json (field_api_generated.h): the decompiler and compiler
 * (src/formats/field_script.h) take a command's name, layout and types from there.
 *
 * <dir>/retail gains (never committed; it is the player's disc):
 *
 *   events/<script>.lua   one per field/<script>.sct: the script as Lua
 *   text/<script>.lua     its messages, keyed by name, with the speaker taken out
 *   names/files.lua       the file and resource names the scripts pass (files.<name>)
 *
 * Extraction decompiles each script, compiles the Lua back and compares the two in the
 * normal form (fs_normal_form: the instructions, operands, expressions, jump targets and
 * messages, in address order), which is a proof that the interpreter does the same on
 * every path. --verify-scripts repeats the comparison from the files on disk.
 *
 * With --scripts, field_script_load asks skies_field_script_compiled for each script it
 * loads: the Lua is compiled to the disc's big-endian format and handed to the unchanged
 * load path (byte order, entry table, body). A script without Lua, or whose Lua does not
 * compile (reported with its line), loads from the disc.
 */

#include "platform.h"
#include "../../formats/field_script.h"
#include "../../game/include/script_data.h"
#include "field_api_generated.h"
#include "field_files.h"
#include "../language/language.h"
#include "../language/language_mod.h"
#include "../language/language_tools.h"
#include "cigar.h"
#include "dreamcast_scenes.h"
#include "moonfish.h"
#include "scripting.h"

#include "lua.h"

#include <SDL3/SDL_timer.h>

#include <dolphin/dvd.h>

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::scripts"

/* script_opcode_table on the host (src/formats/script_data.c): {flags, kind, handler}. */
typedef struct ScriptDescriptor {
    int32_t flags;
    uint16_t kind;
    uint16_t pad;
    void (*handler)(void);
} ScriptDescriptor;
extern const ScriptDescriptor script_opcode_table[];

/* The handlers config/field_script_api.json names, declared only to take their addresses. */
#define DECLARE(handler, lua, layout, types, special) extern void handler(void);
SKIES_FIELD_API(DECLARE)
#undef DECLARE

typedef struct ApiRow {
    void (*handler)(void);
    const char *lua;
    const char *layout;
    const char *types;
    int special;
} ApiRow;

static const ApiRow api_rows[] = {
#define ROW(handler, lua, layout, types, special) {handler, lua, layout, types, special},
    SKIES_FIELD_API(ROW)
#undef ROW
};

/* The opcode table from the descriptor table: each opcode's handler looked up among the
 * API's rows. A handler without a row (none on the USA disc) leaves its opcode unnamed:
 * a script that uses it does not decode. */
static void build_table(FsTable *table) {
    memset(table, 0, sizeof(*table));
    for (unsigned op = 0; op < FS_OPCODES; op++) {
        for (size_t i = 0; i < sizeof(api_rows) / sizeof(api_rows[0]); i++) {
            if (api_rows[i].handler == ((const ScriptDescriptor *)skies_script_descriptor(op))->handler) {
                table->op[op].name = api_rows[i].lua;
                table->op[op].layout = api_rows[i].layout;
                table->op[op].types = api_rows[i].types;
                table->op[op].special = api_rows[i].special;
                break;
            }
        }
    }
}

static void report(int level, const char *message) {
    SkiesLogLevel levels[] = {SKIES_LOG_INFO, SKIES_LOG_WARNING, SKIES_LOG_ERROR};
    skies_log(levels[level < 0 || level > 2 ? 2 : level], MODULE, "%s", message);
}

/* "field/ME017A.sct" -> "me017a"; 0 when it is not a script file's name. */
static int script_name(const char *path, char *out, size_t size) {
    const char *base = strrchr(path, '/') ? strrchr(path, '/') + 1 : path;
    size_t n = strlen(base);
    if (n < 5 || n - 4 >= size) {
        return 0;
    }
    for (size_t i = 0; i < 4; i++) {
        if (tolower((unsigned char)base[n - 4 + i]) != ".sct"[i]) {
            return 0;
        }
    }
    for (size_t i = 0; i < n - 4; i++) {
        out[i] = (char)tolower((unsigned char)base[i]);
    }
    out[n - 4] = 0;
    return 1;
}

static char *read_text(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    if (file == NULL) {
        return NULL;
    }
    fseek(file, 0, SEEK_END);
    long n = ftell(file);
    fseek(file, 0, SEEK_SET);
    char *text = malloc((size_t)(n > 0 ? n : 0) + 1);
    if (text == NULL || (n > 0 && fread(text, 1, (size_t)n, file) != (size_t)n)) {
        fclose(file);
        free(text);
        return NULL;
    }
    fclose(file);
    text[n > 0 ? n : 0] = 0;
    *length = (size_t)(n > 0 ? n : 0);
    return text;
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

/* Compiles <root>/events/<name>.lua with <root>/text/<name>.lua into `out`. Returns 1, 0
 * with `error` set, or -1 when the script has no Lua. */
static int compile_script(lua_State *L, const FsTable *table, FsStrings *strings, const char *root, const char *name,
                          FsBuffer *out, char *error, size_t size) {
    char path[1200], text_path[1200], chunk[96];
    size_t length, text_length;
    snprintf(path, sizeof(path), "%s/events/%s.lua", root, name);
    char *source = read_text(path, &length);
    if (source == NULL) {
        return -1;
    }
    snprintf(text_path, sizeof(text_path), "%s/text/%s.lua", root, name);
    char *text = read_text(text_path, &text_length);
    FsMessages messages = {0};
    int ok = 1;
    if (text != NULL) {
        snprintf(chunk, sizeof(chunk), "text/%s.lua", name);
        ok = skies_field_texts_load(L, text, text_length, chunk, &messages, error, size);
        free(text);
    }
    if (ok) {
        ok = fs_compile(table, strings, &messages, source, length, name, out, error, size);
    }
    fs_messages_free(&messages);
    free(source);
    return ok;
}

/* --------------------------------------------------------------------------- */
/* The disc's scripts */

typedef void (*ScriptVisitor)(void *context, const char *name, const uint8_t *data, size_t length);

/* Every .sct in /field, decompressed, in the disc's order. */
static void walk_scripts(ScriptVisitor visit, void *context) {
    DVDDir dir;
    DVDDirEntry entry;
    skies_progress_next_walk();
    if (!DVDOpenDir("/field", &dir)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "the disc has no /field folder");
        return;
    }
    unsigned int scripts = 0, walked = 0; /* counted first, for the progress */
    char name[64];
    while (DVDReadDir(&dir, &entry)) {
        scripts += !entry.isDir && script_name(entry.name, name, sizeof(name));
    }
    DVDCloseDir(&dir);
    DVDOpenDir("/field", &dir);
    while (DVDReadDir(&dir, &entry)) {
        if (entry.isDir || !script_name(entry.name, name, sizeof(name))) {
            continue;
        }
        if (!skies_progress(walked++, scripts)) {
            break;
        }
        size_t length;
        unsigned char *data = skies_disc_read_whole(entry.entryNum, &length);
        if (data == NULL) {
            skies_log(SKIES_LOG_ERROR, MODULE, "cannot read /field/%s", entry.name);
            continue;
        }
        visit(context, name, data, length);
        free(data);
    }
    DVDCloseDir(&dir);
}

typedef struct Pass {
    const char *root;
    FsTable table;
    FsStrings strings;
    lua_State *L;
    int scripts, converted, same, identical, failed, missing;
    unsigned long raw, unstructured;
} Pass;

/* The compiled bytes against the disc's script: 1 when the normal forms are equal. */
static int same_script(Pass *pass, const char *name, const FsScript *disc, const FsBuffer *compiled,
                       const uint8_t *data, size_t length) {
    FsScript again;
    char error[700];
    int same = 0;
    if (!fs_decode(&again, &pass->table, (const uint8_t *)compiled->data, (uint32_t)compiled->length)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "field/%s.sct: its Lua compiles to a script that does not decode: %s",
                  name, again.problem);
    } else if (!fs_compare(disc, &again, error, sizeof(error))) {
        skies_log(SKIES_LOG_ERROR, MODULE, "field/%s.sct: its Lua does something else: %s", name, error);
    } else {
        same = 1;
        pass->identical += compiled->length == length && memcmp(compiled->data, data, length) == 0;
    }
    fs_free(&again);
    return same;
}

static void extract_one(void *context, const char *name, const uint8_t *data, size_t length) {
    Pass *pass = context;
    FsScript disc;
    FsDecompiled lua;
    char error[700], path[1200];
    pass->scripts++;
    if (!fs_decode(&disc, &pass->table, data, (uint32_t)length)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "field/%s.sct does not decode: %s", name, disc.problem);
        pass->failed++;
        fs_free(&disc);
        return;
    }
    if (!fs_decompile(&disc, name, &pass->strings, &lua, error, sizeof(error))) {
        skies_log(SKIES_LOG_ERROR, MODULE, "field/%s.sct does not convert: %s", name, error);
        pass->failed++;
        fs_decompiled_free(&lua);
        fs_free(&disc);
        return;
    }
    pass->converted++;
    pass->raw += lua.raw;
    pass->unstructured += lua.unstructured;
    FsBuffer text = {0};
    fs_messages_write(&lua.messages, name, &text);
    snprintf(path, sizeof(path), "%s/events/%s.lua", pass->root, name);
    write_text(path, lua.lua.data, lua.lua.length);
    snprintf(path, sizeof(path), "%s/text/%s.lua", pass->root, name);
    write_text(path, text.data, text.length);
    FsBuffer compiled = {0};
    if (!fs_compile(&pass->table, &pass->strings, &lua.messages, lua.lua.data, lua.lua.length, name, &compiled, error,
                    sizeof(error))) {
        skies_log(SKIES_LOG_ERROR, MODULE, "field/%s.sct: its Lua does not compile: %s", name, error);
        pass->failed++;
    } else if (same_script(pass, name, &disc, &compiled, data, length)) {
        pass->same++;
    } else {
        pass->failed++;
    }
    fs_buffer_free(&compiled);
    fs_buffer_free(&text);
    fs_decompiled_free(&lua);
    fs_free(&disc);
}

static void verify_one(void *context, const char *name, const uint8_t *data, size_t length) {
    Pass *pass = context;
    FsScript disc;
    char error[700];
    pass->scripts++;
    if (!fs_decode(&disc, &pass->table, data, (uint32_t)length)) {
        fs_free(&disc);
        pass->failed++;
        return;
    }
    FsBuffer compiled = {0};
    int result = compile_script(pass->L, &pass->table, &pass->strings, pass->root, name, &compiled, error,
                                sizeof(error));
    if (result < 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "field/%s.sct has no script (events/%s.lua)", name, name);
        pass->missing++;
    } else if (result == 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "events/%s.lua does not compile: %s", name, error);
        pass->failed++;
    } else if (same_script(pass, name, &disc, &compiled, data, length)) {
        pass->same++;
    } else {
        pass->failed++;
    }
    fs_buffer_free(&compiled);
    fs_free(&disc);
}

/* names/files.lua into `strings`; 0 when it is missing or does not load. */
static int load_strings(lua_State *L, const char *root, FsStrings *strings) {
    char path[1200], error[600];
    size_t length;
    snprintf(path, sizeof(path), "%s/names/files.lua", root);
    char *source = read_text(path, &length);
    if (source == NULL) {
        return 0;
    }
    int ok = skies_field_strings_load(L, source, length, "names/files.lua", strings, error, sizeof(error));
    if (!ok) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s", error);
    }
    free(source);
    return ok;
}

int skies_field_scripts_extract(const char *root) {
    static Pass pass;
    char path[1200];
    memset(&pass, 0, sizeof(pass));
    pass.root = root;
    build_table(&pass.table);
    skies_script_set_reporter(report);
    snprintf(path, sizeof(path), "%s/events", root);
    int made = skies_script_make_folders(path);
    snprintf(path, sizeof(path), "%s/text", root);
    made = made && skies_script_make_folders(path);
    snprintf(path, sizeof(path), "%s/names", root);
    if (!made || !skies_script_make_folders(path)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot make the folders under %s", root);
        return 0;
    }
    walk_scripts(extract_one, &pass);
    FsBuffer names = {0};
    skies_field_strings_write(&pass.strings, &names);
    snprintf(path, sizeof(path), "%s/names/files.lua", root);
    int wrote = write_text(path, names.data, names.length);
    fs_buffer_free(&names);
    skies_log(SKIES_LOG_INFO, MODULE,
              "--extract-scripts: %d field scripts: %d converted, %d compile back to the same script (%d byte for "
              "byte), %d failed; %lu expressions left as rpn{...}, %lu jumps as if-goto; %zu file names",
              pass.scripts, pass.converted, pass.same, pass.identical, pass.failed, pass.raw, pass.unstructured,
              pass.strings.count);
    fs_strings_free(&pass.strings);
    return wrote && pass.scripts > 0 && pass.failed == 0;
}

int skies_field_scripts_verify(const char *root) {
    static Pass pass;
    memset(&pass, 0, sizeof(pass));
    pass.root = root;
    build_table(&pass.table);
    skies_script_set_reporter(report);
    pass.L = skies_script_open(NULL);
    if (pass.L == NULL) {
        return 0;
    }
    if (!load_strings(pass.L, root, &pass.strings)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--verify-scripts: no field scripts in %s (names/files.lua)", root);
        skies_script_close(pass.L);
        return 0;
    }
    walk_scripts(verify_one, &pass);
    skies_log(SKIES_LOG_INFO, MODULE,
              "--verify-scripts: %d field scripts: %d compile to the disc's script, %d differ or do not compile, %d "
              "have no Lua",
              pass.scripts, pass.same, pass.failed, pass.missing);
    skies_script_close(pass.L);
    fs_strings_free(&pass.strings);
    return pass.scripts > 0 && pass.failed == 0 && pass.missing == 0;
}

/* --------------------------------------------------------------------------- */
/* The hook (--scripts) */

static struct {
    int open;
    int mods_only;              /* no --scripts: only the mods' scripts are compiled */
    char folder[1100];          /* the scripts folder, whose mods/ is searched */
    char mods[SKIES_SCRIPT_MODS_MAX][64];
    int mod_count;              /* in load order: a later mod's script wins */
    int off[SKIES_SCRIPT_MODS_MAX]; /* the mod's field scripts cannot play this run (check_mods) */
    char root[1100];
    FsTable table;
    FsStrings strings;
    lua_State *L;
    unsigned long compiled;
} hook;

/* The mods' additions to scripts they do not replace (events/add/<prefix>.lua, with
 * text/add/<prefix>.lua): each adds its functions to every script whose name starts with
 * <prefix>, in load order. */
#define ADDITIONS_MAX 64

typedef struct Addition {
    int mod;
    char prefix[64];
} Addition;

static Addition additions[ADDITIONS_MAX];
static int addition_count;
static int addition_mod; /* the mod being listed */

static void list_addition(void *context, const char *path, const char *relative) {
    size_t length = strlen(relative);
    (void)context;
    if (strchr(relative, '/') != NULL || length <= 4 || length - 4 >= sizeof(additions[0].prefix)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: an addition is events/add/<script name or its start>.lua; skipped",
                  path);
        return;
    }
    if (addition_count >= ADDITIONS_MAX) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: more than %d additions; skipped", path, ADDITIONS_MAX);
        return;
    }
    additions[addition_count].mod = addition_mod;
    memcpy(additions[addition_count].prefix, relative, length - 4);
    additions[addition_count].prefix[length - 4] = 0;
    addition_count++;
}

static void list_additions(void) {
    char path[1300];
    addition_count = 0;
    for (addition_mod = 0; addition_mod < hook.mod_count; addition_mod++) {
        if (hook.off[addition_mod]) {
            continue;
        }
        snprintf(path, sizeof(path), "%s/mods/%s/events/add", hook.folder, hook.mods[addition_mod]);
        skies_script_list_files(path, ".lua", list_addition, NULL);
    }
    if (addition_count > 0) {
        skies_log(SKIES_LOG_INFO, MODULE, "%d additions to the disc's field scripts from the mods", addition_count);
    }
}

static int additions_for(const char *name) {
    int count = 0;
    for (int i = 0; i < addition_count; i++) {
        count += strncmp(name, additions[i].prefix, strlen(additions[i].prefix)) == 0;
    }
    return count;
}

/* Where `needle` starts a line of `b`, or -1. */
static long line_find(const FsBuffer *b, const char *needle) {
    size_t n = strlen(needle);
    for (size_t at = 0; at + n <= b->length; at++) {
        if ((at == 0 || b->data[at - 1] == '\n') && memcmp(b->data + at, needle, n) == 0) {
            return (long)at;
        }
    }
    return -1;
}

/* Code of the script that ran on into its NAME (`fall_into(NAME)`, the last line of the
 * function before it) calls NAME and returns instead: once NAME is renamed
 * (rename_disc_function), NAME is the wrapper, appended at the file's end where nothing can
 * run on into it, and every call and jump to NAME already reaches it. A call, not
 * `jump(NAME)`: a jump of more than 64 KiB is refused (the game swaps such an offset), and
 * the world map's scripts are larger than that; a call's offset is not swapped. In the
 * world map's me099i to me099q the entry M04034 runs on into M04035, Yafutoma's landing;
 * left as it was, the compiler refused the script ("the next function must be M04035")
 * and none of the mods' additions to it played (perf80, 2026-12-20). */
static void redirect_fall_into(FsBuffer *lua, const char *fn) {
    char from[96], to[96];
    snprintf(from, sizeof(from), "  fall_into(%s)\n", fn);
    snprintf(to, sizeof(to), "  %s()\n  return\n", fn);
    size_t n = strlen(from), done = 0;
    FsBuffer out = {0};
    int changed = 0;
    for (size_t at = 0; at + n <= lua->length; at++) {
        if ((at == 0 || lua->data[at - 1] == '\n') && memcmp(lua->data + at, from, n) == 0) {
            fs_buffer_add(&out, lua->data + done, at - done);
            fs_buffer_add(&out, to, strlen(to));
            done = at + n;
            at = done - 1;
            changed = 1;
        }
    }
    if (!changed) {
        fs_buffer_free(&out);
        return;
    }
    fs_buffer_add(&out, lua->data + done, lua->length - done);
    fs_buffer_free(lua);
    *lua = out;
}

/* The script's `function NAME(` becomes `function NAME_disc(`, without the entry frame
 * (`available(...)`) it starts with, since it is called now, not started; `name` gets the
 * new name. Where the script already has NAME_disc (an earlier addition wrapped NAME, so
 * NAME is now that wrapper), the name is NAME_disc_2, _3, ...: each wrapper then calls the
 * one before it, down to the script's own. Code that ran on into NAME now calls the
 * wrapper (redirect_fall_into). 0 when the script has no such function. */
static int rename_disc_function(FsBuffer *lua, const char *fn, char *name, size_t name_size, char *error,
                                size_t size) {
    char header[96], renamed[96];
    snprintf(header, sizeof(header), "function %s(", fn);
    long at = line_find(lua, header);
    if (at < 0) {
        return 0;
    }
    snprintf(name, name_size, "%s_disc", fn);
    for (int k = 2; snprintf(renamed, sizeof(renamed), "function %s(", name), line_find(lua, renamed) >= 0; k++) {
        if (k > 99) {
            snprintf(error, size, "more than 99 additions wrap %s", fn);
            return -1;
        }
        snprintf(name, name_size, "%s_disc_%d", fn, k);
    }
    size_t head_end = (size_t)at + strlen(header);
    while (head_end < lua->length && lua->data[head_end] != '\n') {
        head_end++;
    }
    size_t body = head_end < lua->length ? head_end + 1 : head_end, skip = body;
    if (lua->length - body >= 12 && memcmp(lua->data + body, "  available(", 12) == 0) {
        while (skip < lua->length && lua->data[skip] != '\n') {
            skip++;
        }
        skip += skip < lua->length;
    }
    FsBuffer out = {0};
    fs_buffer_add(&out, lua->data, (size_t)at);
    fs_buffer_add(&out, renamed, strlen(renamed));
    fs_buffer_add(&out, lua->data + at + strlen(header), body - ((size_t)at + strlen(header)));
    fs_buffer_add(&out, lua->data + skip, lua->length - skip);
    fs_buffer_free(lua);
    *lua = out;
    redirect_fall_into(lua, fn);
    return 1;
}

static int name_char(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
}

/* Appends `text`, with each whole name `from` in it written as `to`. */
static void add_renaming(FsBuffer *lua, const char *text, size_t length, const char *from, const char *to) {
    size_t n = strlen(from), done = 0;
    if (strcmp(from, to) == 0) {
        fs_buffer_add(lua, text, length);
        return;
    }
    for (size_t at = 0; at + n <= length; at++) {
        if (memcmp(text + at, from, n) == 0 && (at == 0 || !name_char(text[at - 1])) &&
            (at + n == length || !name_char(text[at + n]))) {
            fs_buffer_add(lua, text + done, at - done);
            fs_buffer_add(lua, to, strlen(to));
            done = at + n;
            at = done - 1;
        }
    }
    fs_buffer_add(lua, text + done, length - done);
}

/* Appends an addition's source: each `function around.NAME(` ... `end` wraps the script's
 * NAME (renamed NAME_disc) and is left out where the script has no NAME; the rest is
 * appended as it is. Returns the number of functions wrapped, or -1 with `error` set. */
static int append_addition(FsBuffer *lua, const char *source, size_t length, char *error, size_t size) {
    static const char around[] = "function around.";
    size_t at = 0;
    int wrapped = 0;
    fs_buffer_add(lua, "\n", 1);
    while (at < length) {
        size_t end = at;
        while (end < length && source[end] != '\n') {
            end++;
        }
        size_t next = end < length ? end + 1 : end;
        if (end - at > sizeof(around) - 1 && memcmp(source + at, around, sizeof(around) - 1) == 0) {
            char fn[64];
            size_t n = 0, p = at + sizeof(around) - 1;
            while (p < end && source[p] != '(' && n + 1 < sizeof(fn)) {
                fn[n++] = source[p++];
            }
            fn[n] = 0;
            /* The function runs to the first line that is `end` alone. */
            size_t stop = next;
            while (stop < length) {
                size_t line_end = stop;
                while (line_end < length && source[line_end] != '\n') {
                    line_end++;
                }
                size_t len = line_end - stop;
                stop = line_end < length ? line_end + 1 : line_end;
                if ((len == 3 && memcmp(source + line_end - 3, "end", 3) == 0) ||
                    (len == 4 && memcmp(source + line_end - 4, "end\r", 4) == 0)) {
                    break;
                }
            }
            char disc_name[80], called[80];
            int renamed = rename_disc_function(lua, fn, disc_name, sizeof(disc_name), error, size);
            if (renamed < 0) {
                return -1;
            }
            if (renamed > 0) {
                fs_buffer_add(lua, "function ", 9);
                fs_buffer_add(lua, fn, n);
                /* The wrapper calls NAME_disc; past the first wrapper that is another name. */
                snprintf(called, sizeof(called), "%s_disc", fn);
                add_renaming(lua, source + p, stop - p, called, disc_name);
                wrapped++;
            }
            at = stop;
            continue;
        }
        fs_buffer_add(lua, source + at, next - at);
        at = next;
    }
    fs_buffer_add(lua, "\n", 1);
    return wrapped;
}

/* Appends each addition for `name` to the decompiled script: its functions after the
 * script's (append_addition), its messages to the script's (a key the script has is an
 * error), and its mod's names/files.lua to `strings`. Returns 1, or 0 with `error` set. */
static int add_additions(const char *name, FsDecompiled *lua, FsStrings *strings, char *error, size_t size) {
    char path[1400], chunk[128];
    for (int i = 0; i < addition_count; i++) {
        const Addition *a = &additions[i];
        size_t length;
        if (strncmp(name, a->prefix, strlen(a->prefix)) != 0) {
            continue;
        }
        snprintf(path, sizeof(path), "%s/mods/%s/events/add/%s.lua", hook.folder, hook.mods[a->mod], a->prefix);
        char *source = read_text(path, &length);
        if (source == NULL) {
            snprintf(error, size, "%s cannot be read", path);
            return 0;
        }
        int wrapped = append_addition(&lua->lua, source, length, error, size);
        free(source);
        if (wrapped < 0) {
            char reason[400];
            snprintf(reason, sizeof(reason), "%s", error);
            snprintf(error, size, "mod %s: events/add/%s.lua: %s", hook.mods[a->mod], a->prefix, reason);
            return 0;
        }
        snprintf(path, sizeof(path), "%s/mods/%s/text/add/%s.lua", hook.folder, hook.mods[a->mod], a->prefix);
        char *text = read_text(path, &length);
        if (text != NULL) {
            FsMessages messages = {0};
            snprintf(chunk, sizeof(chunk), "text/add/%s.lua", a->prefix);
            int ok = skies_field_texts_load(hook.L, text, length, chunk, &messages, error, size);
            free(text);
            for (size_t m = 0; ok && m < messages.count; m++) {
                const FsMessage *item = &messages.items[m];
                if (fs_messages_find(&lua->messages, item->key) != NULL) {
                    snprintf(error, size, "mod %s: text/add/%s.lua: %s is already a message of %s", hook.mods[a->mod],
                             a->prefix, item->key, name);
                    ok = 0;
                } else {
                    FsMessage *added = fs_messages_add(&lua->messages, item->key, item->name, item->text, item->length,
                                                       item->frame, item->frame_words);
                    added->inline_text = item->inline_text;
                }
            }
            fs_messages_free(&messages);
            lua_settop(hook.L, 0);
            if (!ok) {
                return 0;
            }
        }
        snprintf(path, sizeof(path), "%s/mods/%s", hook.folder, hook.mods[a->mod]);
        load_strings(hook.L, path, strings);
        lua_settop(hook.L, 0);
    }
    return 1;
}

/*
 * A mod's own rooms: its events/<name>.lua for a scene the disc lacks (the Sky Sanctum's
 * me360a). Such a room stands on a file the mod brings for it (files/field/me360a.sct.from,
 * a copy of another scene), and that file would play in the Lua's place if the Lua could
 * not. So each is compiled once here, and a mod is off when one of them does not compile or
 * its field scripts cannot play at all (a European language: the European disc's scripts
 * play, skies_field_script_compiled). An off mod's additions are not made (they are how the
 * player gets into its rooms), its other field scripts do not play, and the files that
 * stand for its scripts are left off the disc (skies_field_mod_scripts_play, mod_files.c),
 * so its rooms do not exist this run and a save in one loads on the world map
 * (missing_room.c).
 */
typedef struct RoomCheck {
    int mod;
    int rooms;
    char failed[64];
    char error[700];
} RoomCheck;

static int disc_has_script(const char *name) {
    char path[96];
    snprintf(path, sizeof(path), "/field/%s.sct", name);
    if (DVDConvertPathToEntrynum(path) >= 0) {
        return 1;
    }
    for (char *c = path; *c != 0; c++) {
        *c = (char)toupper((unsigned char)*c);
    }
    return DVDConvertPathToEntrynum(path) >= 0;
}

static void check_room(void *context, const char *path, const char *relative) {
    RoomCheck *check = context;
    char name[64], root[1300];
    size_t length = strlen(relative);
    FsBuffer out = {0};
    (void)path;
    if (check->failed[0] != 0 || strchr(relative, '/') != NULL || length <= 4 || length - 4 >= sizeof(name)) {
        return; /* events/add/ is not a room */
    }
    for (size_t i = 0; i < length - 4; i++) {
        name[i] = (char)tolower((unsigned char)relative[i]); /* as script_name gives it */
    }
    name[length - 4] = 0;
    if (disc_has_script(name)) {
        return; /* a disc scene: should its Lua fail, the disc's own plays */
    }
    check->rooms++;
    snprintf(root, sizeof(root), "%s/mods/%s", hook.folder, hook.mods[check->mod]);
    if (compile_script(hook.L, &hook.table, &hook.strings, root, name, &out, check->error, sizeof(check->error)) == 0) {
        snprintf(check->failed, sizeof(check->failed), "%s", name);
    }
    fs_buffer_free(&out);
    lua_settop(hook.L, 0);
}

static void check_mods(void) {
    int european = skies_language_european();
    char path[1300];
    for (int i = 0; i < hook.mod_count; i++) {
        RoomCheck check = {0};
        hook.off[i] = european;
        if (european) {
            continue;
        }
        check.mod = i;
        snprintf(path, sizeof(path), "%s/mods/%s/events", hook.folder, hook.mods[i]);
        skies_script_list_files(path, ".lua", check_room, &check);
        if (check.failed[0] != 0) {
            hook.off[i] = 1;
            skies_log(SKIES_LOG_ERROR, MODULE,
                      "mod %s: events/%s.lua does not compile, so the mod's field scripts and rooms are left out: %s",
                      hook.mods[i], check.failed, check.error);
        } else if (check.rooms > 0) {
            skies_log(SKIES_LOG_INFO, MODULE, "mod %s: %d room%s of its own, compiled", hook.mods[i], check.rooms,
                      check.rooms == 1 ? "" : "s");
        }
    }
    if (european && hook.mod_count > 0) {
        skies_log(SKIES_LOG_WARNING, MODULE,
                  "with a European language (%s) the mods' field scripts, their additions and the rooms they add are "
                  "left out: the European disc's scripts play",
                  skies_language_code());
    }
}

int skies_field_mod_scripts_play(const char *mod) {
    for (int i = 0; hook.open && mod != NULL && i < hook.mod_count; i++) {
        if (strcmp(hook.mods[i], mod) == 0) {
            return !hook.off[i];
        }
    }
    return 0;
}

int skies_field_scripts_open(const char *root, const char *folder, int mods_only) {
    char path[1200];
    snprintf(hook.root, sizeof(hook.root), "%s", root);
    snprintf(hook.folder, sizeof(hook.folder), "%s", folder != NULL ? folder : "");
    hook.mods_only = mods_only;
    hook.mod_count = folder != NULL ? skies_script_mods(folder, hook.mods, SKIES_SCRIPT_MODS_MAX) : 0;
    if (mods_only && hook.mod_count <= 0) {
        return 1; /* nothing to compile: every field script loads from the disc */
    }
    build_table(&hook.table);
    hook.L = skies_script_open(NULL);
    if (hook.L == NULL) {
        return 0;
    }
    if (!load_strings(hook.L, root, &hook.strings)) {
        snprintf(path, sizeof(path), "%s/names/files.lua", root);
        if (!mods_only) {
            skies_log(SKIES_LOG_WARNING, MODULE,
                      "no field scripts (%s is missing; run --extract-scripts again): the disc's field scripts play",
                      path);
            skies_script_close(hook.L);
            hook.L = NULL;
            return 1;
        }
        /* The mods' scripts need no converted disc: files.<name> then holds only the names
         * the mods bring. */
        skies_log(SKIES_LOG_INFO, MODULE, "no %s: the mods' scripts get only their own files.<name>", path);
    }
    /* Each mod's own names (names/files.lua), for files the disc lacks; a disc name keeps
     * its value, and a later mod's wins over an earlier one's. */
    for (int i = hook.mod_count - 1; i >= 0; i--) {
        snprintf(path, sizeof(path), "%s/mods/%s", hook.folder, hook.mods[i]);
        load_strings(hook.L, path, &hook.strings);
    }
    hook.open = 1;
    check_mods();
    list_additions();
    if (mods_only) {
        skies_log(SKIES_LOG_INFO, MODULE, "field scripts: the mods' own play (%d mods); the rest load from the disc",
                  hook.mod_count);
    } else {
        skies_log(SKIES_LOG_INFO, MODULE, "field scripts load from %s/events", root);
    }
    return 1;
}

void *skies_field_script_compiled(const char *path, unsigned int *length) {
    static FsBuffer out;
    static int said;
    char name[64], error[700];
    if (!hook.open || path == NULL || !script_name(path, name, sizeof(name))) {
        return NULL;
    }
    /* The European disc's scripts play (decision 0046); the Lua here was converted from the
     * US disc's, which hold English alone. */
    if (skies_language_european()) {
        if (!said) {
            said = 1;
            skies_log(SKIES_LOG_WARNING, MODULE, "--scripts: the field scripts are the European disc's (%s), not "
                      "the Lua in %s/events", skies_language_code(), hook.root);
        }
        return NULL;
    }
    fs_buffer_free(&out);
    /* A mod's events/<name>.lua first, the last mod in load order winning; then, with
     * --scripts, the player's converted ones. */
    int result = -1;
    const char *from = NULL;
    char mod_root[1300];
    for (int i = hook.mod_count - 1; i >= 0 && result == -1; i--) {
        if (hook.off[i]) {
            continue; /* check_mods */
        }
        snprintf(mod_root, sizeof(mod_root), "%s/mods/%s", hook.folder, hook.mods[i]);
        result = compile_script(hook.L, &hook.table, &hook.strings, mod_root, name, &out, error, sizeof(error));
        from = hook.mods[i];
    }
    if (result == -1) {
        from = NULL;
        if (hook.mods_only) {
            lua_settop(hook.L, 0);
            return NULL;
        }
        result = compile_script(hook.L, &hook.table, &hook.strings, hook.root, name, &out, error, sizeof(error));
    }
    lua_settop(hook.L, 0);
    if (from != NULL && result == 1) {
        skies_log(SKIES_LOG_INFO, MODULE, "field script %s from mod %s: events/%s.lua (%zu bytes)", path, from, name,
                  out.length);
    }
    if (result <= 0) {
        if (result == 0) {
            skies_log(SKIES_LOG_ERROR, MODULE, "events/%s.lua does not compile, so the disc's script plays: %s", name,
                      error);
        }
        return NULL;
    }
    if (from == NULL && (hook.compiled++ < 3 || hook.compiled % 50 == 0)) {
        skies_log(SKIES_LOG_INFO, MODULE, "field script %s from events/%s.lua (%zu bytes)", path, name, out.length);
    }
    *length = (unsigned int)out.length;
    return out.data; /* ours until the next call */
}

/* --------------------------------------------------------------------------- */
/* Built-in changes (--quick-moonfish, --cigar, --dreamcast-scenes, the US text's fixes) */

static int cigar;

void skies_cigar_enable(int on) { cigar = on; }
int skies_cigar(void) { return cigar; }

static int dreamcast_scenes;

void skies_dreamcast_scenes_enable(int on) { dreamcast_scenes = on; }
int skies_dreamcast_scenes(void) { return dreamcast_scenes; }

static int patch_moonfish(FsDecompiled *lua, FsBuffer *out, char *error, size_t size) {
    return skies_moonfish_patch(lua->lua.data, lua->lua.length, &lua->messages, out, error, size);
}

static int patch_cigar(FsDecompiled *lua, FsBuffer *out, char *error, size_t size) {
    return skies_cigar_patch(lua->lua.data, lua->lua.length, out, error, size);
}

static int patch_ramirez(FsDecompiled *lua, FsBuffer *out, char *error, size_t size) {
    return skies_ramirez_patch(lua->lua.data, lua->lua.length, out, error, size);
}

static int patch_merchant(FsDecompiled *lua, FsBuffer *out, char *error, size_t size) {
    return skies_merchant_patch(lua->lua.data, lua->lua.length, &lua->messages, out, error, size);
}

/*
 * A misspelt speaker in the US text, put right (on by default, --no-text-fixes turns it
 * off; docs/restorations.md). The US
 * scripts name Gilder "Giler" on his first line on the Delphinus, "Hey, Vyse... Before we
 * set sail" (message Ms034a015, in each of the five scripts below). Any message of the
 * script whose speaker is the wrong name takes the right one; the rest of its text, and
 * the logic, are unchanged. Returns -1 when no speaker needs it (another language's text,
 * or a scripts folder that has it right already), and the script then loads as it is.
 */
static const struct {
    const char *wrong;
    const char *right;
} speaker_fixes[] = {
    {"Giler", "Gilder"},
};

static int text_fixes = 1;

void skies_text_fixes_enable(int on) { text_fixes = on; }
int skies_text_fixes(void) { return text_fixes; }

static int fix_speakers(FsMessages *messages) {
    int fixed = 0;
    for (size_t i = 0; i < messages->count; i++) {
        FsMessage *m = &messages->items[i];
        char speaker[64];
        size_t rest = fs_speaker_split(m->text, m->length, speaker, sizeof(speaker));
        for (size_t f = 0; rest != 0 && f < sizeof(speaker_fixes) / sizeof(speaker_fixes[0]); f++) {
            if (strcmp(speaker, speaker_fixes[f].wrong) != 0) {
                continue;
            }
            FsBuffer text = {0};
            fs_speaker_join(speaker_fixes[f].right, m->text + rest, m->length - rest, &text);
            free(m->text);
            m->text = (uint8_t *)text.data;
            m->length = text.length;
            fixed++;
            break;
        }
    }
    return fixed;
}

static int patch_text(FsDecompiled *lua, FsBuffer *out, char *error, size_t size) {
    if (fix_speakers(&lua->messages) == 0) {
        return -1;
    }
    (void)error;
    (void)size;
    fs_buffer_add(out, lua->lua.data, lua->lua.length);
    return 1;
}

/* Each option that changes a scene as it loads: at most one a script. */
typedef struct BuiltInChange {
    const char *script;
    int (*enabled)(void);
    int (*patch)(FsDecompiled *lua, FsBuffer *out, char *error, size_t size);
    const char *option;
    const char *done;
} BuiltInChange;

static const BuiltInChange changes[] = {
    {SKIES_MOONFISH_SCRIPT, skies_quick_moonfish, patch_moonfish, "--quick-moonfish", "feeds several Moonfish a round"},
    {SKIES_CIGAR_SCRIPT, skies_cigar, patch_cigar, "--cigar", "has Gilder's cigar back"},
    {SKIES_RAMIREZ_SCRIPT, skies_dreamcast_scenes, patch_ramirez, "--dreamcast-scenes", "has the blood on Ramirez's hand back"},
    {SKIES_MERCHANT_SCRIPT, skies_dreamcast_scenes, patch_merchant, "--dreamcast-scenes", "has the merchant's greeting back"},
    {"me034a", skies_text_fixes, patch_text, "text fixes", "names Gilder right"},
    {"me034d", skies_text_fixes, patch_text, "text fixes", "names Gilder right"},
    {"me034g", skies_text_fixes, patch_text, "text fixes", "names Gilder right"},
    {"me035d", skies_text_fixes, patch_text, "text fixes", "names Gilder right"},
    {"me035g", skies_text_fixes, patch_text, "text fixes", "names Gilder right"},
};

/*
 * A built-in change to a scene (docs/quick-move.md, moonfish.c; docs/restorations.md,
 * cigar.c, dreamcast_scenes.c), and the mods' additions (events/add/, docs/modding/field-scripts.md): whatever
 * bytes are about to load (the disc's, a mod's, or --scripts' own), decompiled, given the
 * additions, changed and compiled again. A built-in change this script does not need, or that
 * cannot be made (logged), is left out, and the mods' additions, if any, then go in alone.
 * NULL, and the bytes load as they are, when nothing is left to put in, or it does not
 * compile (logged). The US text's fixes (patch_text) are on unless --no-text-fixes.
 */
void *skies_field_script_patched(const char *path, const void *data, unsigned int *length) {
    static FsBuffer out;
    static FsTable table;
    static int table_built;
    char name[64], error[700];
    const BuiltInChange *change = NULL;
    if (path == NULL || data == NULL || !script_name(path, name, sizeof(name))) {
        return NULL;
    }
    for (size_t i = 0; i < sizeof(changes) / sizeof(changes[0]) && change == NULL; i++) {
        if (strcmp(name, changes[i].script) == 0 && changes[i].enabled()) {
            change = &changes[i];
        }
    }
    int added = hook.open ? additions_for(name) : 0;
    if (change == NULL && added == 0) {
        return NULL;
    }
    if (!table_built) {
        build_table(&table);
        table_built = 1;
    }
    FsScript script;
    FsStrings strings = {0};
    FsDecompiled lua = {0};
    FsBuffer patched = {0};
    int ok = 0, patch = 0;
    fs_buffer_free(&out);
    if (!fs_decode(&script, &table, data, *length)) {
        snprintf(error, sizeof(error), "it does not decode: %s", script.problem);
    } else if (fs_decompile(&script, name, &strings, &lua, error, sizeof(error)) &&
               (added == 0 || add_additions(name, &lua, &strings, error, sizeof(error)))) {
        /* A patch returns -1 when this script needs no change (patch_text); the mods'
         * additions, if any, then still go in. */
        if (change != NULL) {
            patch = change->patch(&lua, &patched, error, sizeof(error));
        } else {
            fs_buffer_add(&patched, lua.lua.data, lua.lua.length); /* the additions alone */
            patch = 1;
        }
        if (patch == 0 && added > 0) {
            /* What the change looks for may be gone, or there twice, with the additions in. */
            skies_log(SKIES_LOG_WARNING, MODULE, "%s: not made in %s, which has mods' additions: %s", change->option,
                      path, error);
            fs_buffer_free(&patched);
            patch = -1;
        }
        if (patch < 0 && added > 0) {
            fs_buffer_add(&patched, lua.lua.data, lua.lua.length);
            patch = 1;
            change = NULL; /* nothing of the built-in change went in */
        }
        if (patch > 0 && fs_compile(&table, &strings, &lua.messages, patched.data, patched.length, name, &out,
                                    error, sizeof(error))) {
            FsScript check;
            ok = fs_decode(&check, &table, (const uint8_t *)out.data, (uint32_t)out.length);
            if (!ok) {
                snprintf(error, sizeof(error), "the changed script does not decode: %s", check.problem);
            }
            fs_free(&check);
        }
    }
    fs_buffer_free(&patched);
    fs_decompiled_free(&lua);
    fs_strings_free(&strings);
    fs_free(&script);
    if (!ok) {
        if (patch >= 0) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s: %s plays as it is: %s",
                      change != NULL ? change->option : "the mods' additions", path, error);
        }
        fs_buffer_free(&out);
        return NULL;
    }
    if (added > 0) {
        skies_log(SKIES_LOG_INFO, MODULE, "%s: %d addition%s from the mods", path, added, added == 1 ? "" : "s");
    }
    if (change != NULL) {
        skies_log(SKIES_LOG_INFO, MODULE, "%s: %s %s (%zu bytes)", change->option, path, change->done, out.length);
    }
    *length = (unsigned int)out.length;
    return out.data; /* ours until the next call */
}

/*
 * skies: language (decision 0048). With Japanese, each field script plays the US logic with
 * the Japanese disc's text. The two discs' scripts name their messages alike (entry names
 * such as M01100009: 258 scripts, all but three US-only and six JP-only names shared), and
 * nine scripts differ in logic, five of them by US fixes (me002c, me532a, me547a, me562a,
 * me579a). So the US script is decompiled, each named message takes the text of the JP
 * message of the same name, the inline text (print_text) takes the JP script's when both
 * have as many, and the script is compiled again. A message the JP script lacks stays
 * English; a script that cannot be converted plays in English, which the log says.
 */
static int japanese_text(FsMessages *us, const FsMessages *jp, unsigned *named, unsigned *kept, unsigned *inlined) {
    size_t us_inline = 0, jp_inline = 0, i, j;
    for (i = 0; i < us->count; i++) {
        us_inline += us->items[i].inline_text != 0;
    }
    for (i = 0; i < jp->count; i++) {
        jp_inline += jp->items[i].inline_text != 0;
    }
    for (i = 0; i < us->count; i++) {
        FsMessage *m = &us->items[i];
        const FsMessage *from = NULL;
        if (m->inline_text) {
            if (us_inline == jp_inline) {
                from = fs_messages_find(jp, m->key);
            }
        } else if (m->name != NULL) {
            for (j = 0; j < jp->count && from == NULL; j++) {
                if (jp->items[j].name != NULL && strcmp(jp->items[j].name, m->name) == 0) {
                    from = &jp->items[j];
                }
            }
        }
        if (from == NULL) {
            *kept += 1;
            continue;
        }
        uint8_t *text = malloc(from->length != 0 ? from->length : 1);
        if (text == NULL) {
            return 0;
        }
        memcpy(text, from->text, from->length);
        free(m->text);
        m->text = text;
        m->length = from->length;
        if (m->inline_text) {
            *inlined += 1;
        } else {
            *named += 1;
        }
    }
    return 1;
}

/* What the last call did, for --check-language-scripts. */
static unsigned last_named, last_kept, last_inlined;
static char last_error[700];

/*
 * skies: language (decision 0058). A language mod's text over a field script: the disc's
 * script (or --scripts' own) decompiled, its messages in the mod's words where the mod has
 * them and in the page's bytes everywhere (skies_language_mod_messages), compiled again. The
 * European disc's scripts hold every language's messages behind byte 87, which stays 0, and
 * name the English ones as the US disc does.
 * In: the script's name and bytes. Out: the new script in `out`, or 0 with last_error set, and
 *     the disc's then plays with its own punctuation misdrawn.
 * Side effects: sets last_named and last_kept.
 * Confirmed: --check-language on both discs (docs/language.md).
 */
static int mod_script(const FsTable *table, const char *name, const void *data, unsigned int length, FsBuffer *out) {
    const SkiesTextReading reading = skies_language_european() ? SKIES_READ_WINDOWS_1252 : SKIES_READ_SHIFT_JIS;
    SkiesLanguageModCount count = {0, 0};
    FsScript script;
    FsStrings strings = {0};
    FsDecompiled lua = {0};
    char error[700] = "";
    int ok = 0;
    if (!fs_decode(&script, table, data, length)) {
        snprintf(error, sizeof(error), "the script does not decode: %s", script.problem);
    } else if (fs_decompile(&script, name, &strings, &lua, error, sizeof(error))) {
        if (skies_text_fixes()) {
            fix_speakers(&lua.messages);
        }
        if (!skies_language_mod_messages(name, &lua.messages, reading, &count, error, sizeof(error))) {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s: the scene plays in English", error);
        }
        if (fs_compile(table, &strings, &lua.messages, lua.lua.data, lua.lua.length, name, out, error,
                       sizeof(error))) {
            FsScript check;
            ok = fs_decode(&check, table, (const uint8_t *)out->data, (uint32_t)out->length);
            if (!ok) {
                snprintf(error, sizeof(error), "the translated script does not decode: %s", check.problem);
            }
            fs_free(&check);
        }
    }
    fs_decompiled_free(&lua);
    fs_strings_free(&strings);
    fs_free(&script);
    last_named = count.translated;
    last_kept = count.kept;
    last_inlined = 0;
    snprintf(last_error, sizeof(last_error), "%s", ok ? "" : error);
    return ok;
}

/*
 * Japanese text over a US field script (decision 0048), or a language mod's (mod_script).
 * Game: every field scene's dialogue, in Japanese, with the US script's logic and fixes.
 * In: the script's disc path, the US script as field_script_load has it (after --scripts),
 *     and its length; the Japanese disc (skies_disc_read) for the same path.
 * Out: a new script, ours until the next call, with *length set; NULL to keep the US one
 *     (not Japanese, no Japanese script, or a splice that does not decode back).
 * Side effects: logs "Japanese: ..." once a script; sets last_named/kept/inlined/error.
 * Confirmed: --check-language-scripts, 258 of 258 scripts (25,344 messages, 57 inline
 *     texts); ja runs of the opening route through the first battles and Antonio, no fault.
 */
void *skies_field_script_language(const char *path, const void *data, unsigned int *length) {
    static FsBuffer out;
    static FsTable table;
    static int table_built;
    char name[64], error[700];
    const char *file;
    if (path == NULL || data == NULL || (!skies_language_japanese() && !skies_language_is_mod()) ||
        !script_name(path, name, sizeof(name))) {
        return NULL;
    }
    if (!table_built) {
        build_table(&table);
        table_built = 1;
    }
    uint64_t start = SDL_GetTicksNS();
    if (skies_language_is_mod()) {
        fs_buffer_free(&out);
        if (!mod_script(&table, name, data, *length, &out)) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s: %s plays in English: %s", skies_language_code(), path, last_error);
            fs_buffer_free(&out);
            return NULL;
        }
        skies_log(SKIES_LOG_INFO, MODULE, "%s: %s: %u messages translated, %u in English (%zu bytes, %.1f ms)",
                  skies_language_code(), path, last_named, last_kept, out.length,
                  (double)(SDL_GetTicksNS() - start) / 1e6);
        *length = (unsigned int)out.length;
        return out.data; /* ours until the next call */
    }
    size_t packed_length = 0, jp_length = 0;
    file = strstr(path, "field/") != NULL ? strstr(path, "field/") : path;
    unsigned char *packed = skies_disc_read(skies_disc_get(SKIES_DISC_JP), file, &packed_length);
    unsigned char *jp_data = packed != NULL ? skies_aklz_unpack(packed, packed_length, &jp_length) : NULL;
    if (packed != NULL && jp_data == NULL) {
        jp_data = packed; /* stored plain */
        jp_length = packed_length;
        packed = NULL;
    }
    free(packed);
    if (jp_data == NULL) {
        snprintf(last_error, sizeof(last_error), "not on the Japanese disc");
        skies_log(SKIES_LOG_WARNING, MODULE, "Japanese: %s is not on the Japanese disc; it plays in English", path);
        return NULL;
    }
    FsScript script, jp_script;
    FsStrings strings = {0}, jp_strings = {0};
    FsDecompiled lua = {0}, jp_lua = {0};
    unsigned named = 0, kept = 0, inlined = 0;
    int ok = 0;
    error[0] = 0;
    fs_buffer_free(&out);
    memset(&jp_script, 0, sizeof(jp_script));
    if (!fs_decode(&script, &table, data, *length)) {
        snprintf(error, sizeof(error), "the US script does not decode: %s", script.problem);
    } else if (!fs_decode(&jp_script, &table, jp_data, (uint32_t)jp_length)) {
        snprintf(error, sizeof(error), "the Japanese script does not decode: %s", jp_script.problem);
    } else if (fs_decompile(&script, name, &strings, &lua, error, sizeof(error)) &&
               fs_decompile(&jp_script, name, &jp_strings, &jp_lua, error, sizeof(error))) {
        if (!japanese_text(&lua.messages, &jp_lua.messages, &named, &kept, &inlined)) {
            snprintf(error, sizeof(error), "out of memory");
        } else if (fs_compile(&table, &strings, &lua.messages, lua.lua.data, lua.lua.length, name, &out, error,
                              sizeof(error))) {
            FsScript check;
            ok = fs_decode(&check, &table, (const uint8_t *)out.data, (uint32_t)out.length);
            if (!ok) {
                snprintf(error, sizeof(error), "the spliced script does not decode: %s", check.problem);
            }
            fs_free(&check);
        }
    }
    fs_decompiled_free(&jp_lua);
    fs_decompiled_free(&lua);
    fs_strings_free(&jp_strings);
    fs_strings_free(&strings);
    fs_free(&jp_script);
    fs_free(&script);
    free(jp_data);
    last_named = named;
    last_kept = kept;
    last_inlined = inlined;
    snprintf(last_error, sizeof(last_error), "%s", ok ? "" : error);
    if (!ok) {
        skies_log(SKIES_LOG_WARNING, MODULE, "Japanese: %s plays in English: %s", path, error);
        fs_buffer_free(&out);
        return NULL;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "Japanese: %s: %u messages and %u inline texts in Japanese, %u kept (%zu bytes, %.1f ms)",
              path, named, inlined, kept, out.length, (double)(SDL_GetTicksNS() - start) / 1e6);
    *length = (unsigned int)out.length;
    return out.data; /* ours until the next call */
}

/*
 * --check-language-scripts <report> (decision 0048; a language mod's too, 0058): every field script of the disc the game
 * runs from through skies_field_script_language, one line each (script, result, messages in
 * Japanese, inline texts in Japanese, messages kept in English, the reason when it plays in
 * English). Returns 0 when the report cannot be written or neither
 * Japanese nor a language mod is chosen.
 */
int skies_check_language_scripts(const char *report_path) {
    FILE *report;
    DVDDir dir;
    DVDDirEntry entry;
    unsigned scripts = 0, spliced = 0, named = 0, kept = 0, inlined = 0;
    if (!skies_language_japanese() && !skies_language_is_mod()) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--check-language-scripts needs --language ja or a language mod's");
        return 0;
    }
    report = fopen(report_path, "w");
    if (report == NULL || !DVDOpenDir("/field", &dir)) {
        if (report != NULL) {
            fclose(report);
        }
        return 0;
    }
    while (DVDReadDir(&dir, &entry)) {
        char path[300], name[64];
        size_t size;
        if (entry.isDir || !script_name(entry.name, name, sizeof(name))) {
            continue;
        }
        snprintf(path, sizeof(path), "/field/%s", entry.name);
        unsigned char *data = skies_disc_read_whole(DVDConvertPathToEntrynum(path), &size);
        if (data == NULL) {
            fprintf(report, "%s\tunreadable\n", path);
            continue;
        }
        unsigned int length = (unsigned int)size;
        scripts++;
        if (skies_field_script_language(path, data, &length) != NULL) {
            spliced++;
            fprintf(report, "%s\t%s\t%u\t%u\t%u\n", path, skies_language_is_mod() ? skies_language_code() : "japanese",
                    last_named, last_inlined, last_kept);
        } else {
            fprintf(report, "%s\tenglish\t%u\t%u\t%u\t%s\n", path, last_named, last_inlined, last_kept, last_error);
        }
        named += last_named;
        kept += last_kept;
        inlined += last_inlined;
        free(data);
    }
    DVDCloseDir(&dir);
    fclose(report);
    skies_log(SKIES_LOG_INFO, MODULE,
              "--check-language-scripts: %u of %u scripts in %s; %u messages and %u inline texts spliced, %u kept",
              spliced, scripts, skies_language_is_mod() ? skies_language_code() : "Japanese", named, inlined, kept);
    return 1;
}

int skies_field_script_messages(const char *name, const void *data, unsigned int length, FsMessages *messages) {
    static FsTable table;
    static int table_built;
    FsScript script;
    FsStrings strings = {0};
    FsDecompiled lua = {0};
    char error[700] = "";
    int ok = 0;
    if (!table_built) {
        build_table(&table);
        table_built = 1;
    }
    if (!fs_decode(&script, &table, data, length)) {
        snprintf(error, sizeof(error), "the script does not decode: %s", script.problem);
    } else if (fs_decompile(&script, name, &strings, &lua, error, sizeof(error))) {
        if (skies_text_fixes()) {
            fix_speakers(&lua.messages);
        }
        *messages = lua.messages;
        memset(&lua.messages, 0, sizeof(lua.messages));
        ok = 1;
    }
    if (!ok) {
        skies_log(SKIES_LOG_WARNING, MODULE, "field/%s.sct: %s", name, error);
    }
    fs_decompiled_free(&lua);
    fs_strings_free(&strings);
    fs_free(&script);
    return ok;
}

int skies_field_scripts_each(void (*visit)(void *context, const char *name, FsMessages *messages), void *context) {
    DVDDir dir;
    DVDDirEntry entry;
    if (!DVDOpenDir("/field", &dir)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "the disc has no field scripts");
        return 0;
    }
    while (DVDReadDir(&dir, &entry)) {
        char path[300], name[64];
        size_t size;
        FsMessages messages = {0};
        unsigned char *data;
        if (entry.isDir || !script_name(entry.name, name, sizeof(name))) {
            continue;
        }
        snprintf(path, sizeof(path), "/field/%s", entry.name);
        data = skies_disc_read_whole(DVDConvertPathToEntrynum(path), &size);
        if (data != NULL && skies_field_script_messages(name, data, (unsigned int)size, &messages)) {
            visit(context, name, &messages);
            fs_messages_free(&messages);
        }
        free(data);
    }
    DVDCloseDir(&dir);
    return 1;
}
