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
            if (api_rows[i].handler == script_opcode_table[op].handler) {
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
    char root[1100];
    FsTable table;
    FsStrings strings;
    lua_State *L;
    unsigned long compiled;
} hook;

int skies_field_scripts_open(const char *root) {
    char path[1200];
    snprintf(hook.root, sizeof(hook.root), "%s", root);
    build_table(&hook.table);
    hook.L = skies_script_open(NULL);
    if (hook.L == NULL) {
        return 0;
    }
    if (!load_strings(hook.L, root, &hook.strings)) {
        snprintf(path, sizeof(path), "%s/names/files.lua", root);
        skies_log(SKIES_LOG_WARNING, MODULE,
                  "no field scripts (%s is missing; run --extract-scripts again): the disc's field scripts play", path);
        skies_script_close(hook.L);
        hook.L = NULL;
        return 1;
    }
    hook.open = 1;
    skies_log(SKIES_LOG_INFO, MODULE, "field scripts load from %s/events", root);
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
    int result = compile_script(hook.L, &hook.table, &hook.strings, hook.root, name, &out, error, sizeof(error));
    lua_settop(hook.L, 0);
    if (result <= 0) {
        if (result == 0) {
            skies_log(SKIES_LOG_ERROR, MODULE, "events/%s.lua does not compile, so the disc's script plays: %s", name,
                      error);
        }
        return NULL;
    }
    if (hook.compiled++ < 3 || hook.compiled % 50 == 0) {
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
 * cigar.c, dreamcast_scenes.c): whatever bytes are about to load (the disc's, or --scripts' own), decompiled,
 * changed and compiled again. NULL, and the bytes load as they are, when no option that is
 * on changes this script, the script needs no change, or the change cannot be made (logged
 * once a scene). The US text's fixes (patch_text) are on unless --no-text-fixes.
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
    if (change == NULL) {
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
    } else if (fs_decompile(&script, name, &strings, &lua, error, sizeof(error))) {
        /* A patch returns -1 when this script needs no change (patch_text). */
        patch = change->patch(&lua, &patched, error, sizeof(error));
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
            skies_log(SKIES_LOG_WARNING, MODULE, "%s: %s plays as it is: %s", change->option, path, error);
        }
        fs_buffer_free(&out);
        return NULL;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "%s: %s %s (%zu bytes)", change->option, path, change->done, out.length);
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
