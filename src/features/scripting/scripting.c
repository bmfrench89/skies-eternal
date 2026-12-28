/*
 * The embedded Lua 5.4 runtime (scripting.h; decision 0023; docs/enemy-scripts.md).
 */

#include "scripting.h"

#include "lauxlib.h"
#include "lua.h"
#include "lualib.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --------------------------------------------------------------------------- */
/* Reporting */

static void report_stderr(int level, const char *message) {
    static const char *const names[] = {"info", "warning", "error"};
    fprintf(stderr, "[scripts %s] %s\n", names[level < 0 || level > 2 ? 2 : level], message);
}

static SkiesScriptReporter reporter = report_stderr;

void skies_script_set_reporter(SkiesScriptReporter function) {
    reporter = function != NULL ? function : report_stderr;
}

void skies_script_report(int level, const char *format, ...) {
    char message[2048];
    va_list args;
    va_start(args, format);
    vsnprintf(message, sizeof(message), format, args);
    va_end(args);
    reporter(level, message);
}

/* --------------------------------------------------------------------------- */
/* The state: memory and instruction limits */

typedef struct ScriptState {
    size_t used;
    long instructions;
    SkiesScriptCallWatcher watcher;
    void *watcher_context;
    char root[1024];
} ScriptState;

static void *allocate(void *ud, void *pointer, size_t old_size, size_t new_size) {
    ScriptState *state = ud;
    size_t old = pointer != NULL ? old_size : 0;
    void *block;

    if (new_size == 0) {
        state->used -= old;
        free(pointer);
        return NULL;
    }
    if (state->used - old + new_size > SKIES_SCRIPT_MEMORY_LIMIT) {
        return NULL; /* Lua raises "not enough memory" */
    }
    block = realloc(pointer, new_size);
    if (block != NULL) {
        state->used = state->used - old + new_size;
    }
    return block;
}

static ScriptState *state_of(lua_State *L) {
    void *ud;
    lua_getallocf(L, &ud);
    return ud;
}

#define HOOK_EVERY 1000

static void count_hook(lua_State *L, lua_Debug *debug) {
    ScriptState *state = state_of(L);
    if (debug->event == LUA_HOOKCALL || debug->event == LUA_HOOKTAILCALL) {
        if (state->watcher != NULL && lua_getinfo(L, "S", debug) && debug->what[0] == 'L') {
            state->watcher(state->watcher_context, L, debug->linedefined);
        }
        return;
    }
    state->instructions += HOOK_EVERY;
    if (state->instructions > SKIES_SCRIPT_INSTRUCTION_LIMIT) {
        state->instructions = 0;
        luaL_error(L, "the script ran more than %d instructions without returning",
                   (int)SKIES_SCRIPT_INSTRUCTION_LIMIT);
    }
}

/* The message handler: a message gets the traceback; any other error value (the enemy
 * API's markers) passes through unchanged. */
static int traceback(lua_State *L) {
    if (lua_type(L, 1) != LUA_TSTRING) {
        lua_pushvalue(L, 1);
        return 1;
    }
    luaL_traceback(L, L, lua_tostring(L, 1), 1);
    return 1;
}

void skies_script_watch_calls(lua_State *L, SkiesScriptCallWatcher watcher, void *context) {
    ScriptState *state = state_of(L);
    state->watcher = watcher;
    state->watcher_context = context;
    lua_sethook(L, count_hook, LUA_MASKCOUNT | (watcher != NULL ? LUA_MASKCALL : 0), HOOK_EVERY);
}

int skies_script_call(lua_State *L, int arguments, int results) {
    int base = lua_gettop(L) - arguments;
    int status;

    state_of(L)->instructions = 0;
    lua_pushcfunction(L, traceback);
    lua_insert(L, base);
    status = lua_pcall(L, arguments, results, base);
    lua_remove(L, base);
    return status == LUA_OK;
}

/* --------------------------------------------------------------------------- */
/* Constant names */

static const char *const keywords[] = {"and",   "break", "do",     "else", "elseif", "end",   "false", "for",
                                       "function", "goto", "if",   "in",   "local",  "nil",   "not",   "or",
                                       "repeat", "return", "then", "true", "until",  "while", NULL};

int skies_script_is_keyword(const char *name) {
    for (int i = 0; keywords[i] != NULL; i++) {
        if (strcmp(name, keywords[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

void skies_script_constant_name(const char *text, char *out, size_t size) {
    size_t n = 0;
    int gap = 0;

    if (size == 0) {
        return;
    }
    for (const unsigned char *p = (const unsigned char *)text; *p != 0 && n + 2 < size; p++) {
        if (isalnum(*p) && *p < 0x80) {
            if (gap && n > 0) {
                out[n++] = '_';
            }
            gap = 0;
            if (n == 0 && isdigit(*p)) {
                out[n++] = '_';
            }
            out[n++] = (char)tolower(*p);
        } else if (*p == ' ' || *p == '-' || *p == '_' || *p == '/' || *p == '.') {
            gap = 1;
        }
        /* Other punctuation (an apostrophe, say) and non-ASCII bytes are dropped. */
    }
    out[n] = 0;
}

/* --------------------------------------------------------------------------- */
/* Strict constant tables */

const char *const skies_script_constant_tables[] = {"moves", "spells", "plays", NULL};

static const char *singular(const char *table) {
    if (strcmp(table, "moves") == 0) {
        return "move";
    }
    if (strcmp(table, "spells") == 0) {
        return "spell";
    }
    if (strcmp(table, "plays") == 0) {
        return "play kind";
    }
    if (strcmp(table, "kinds") == 0) {
        return "kind";
    }
    if (strcmp(table, "files") == 0) {
        return "folder";
    }
    if (strncmp(table, "files.", 6) == 0) {
        return "file";
    }
    return "constant";
}

static int distance(const char *a, const char *b) {
    size_t la = strlen(a), lb = strlen(b);
    int row[64 + 1];
    if (lb > 64) {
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
            int cost = a[i - 1] == b[j - 1] ? 0 : 1;
            int best = previous + cost;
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

/* "no move named 'x'" and the closest names, into `out`. The table is at `index`. */
static void missing_message(lua_State *L, int index, const char *table, const char *name, char *out, size_t size) {
    const char *best[3] = {NULL, NULL, NULL};
    int scores[3] = {99, 99, 99};
    int limit = (int)strlen(name) / 3 + 2;

    index = lua_absindex(L, index);
    lua_pushnil(L);
    while (lua_next(L, index) != 0) {
        lua_pop(L, 1);
        if (lua_type(L, -1) == LUA_TSTRING) {
            const char *key = lua_tostring(L, -1);
            int score = distance(name, key);
            for (int k = 0; k < 3; k++) {
                if (score <= limit && score < scores[k]) {
                    for (int m = 2; m > k; m--) {
                        scores[m] = scores[m - 1];
                        best[m] = best[m - 1];
                    }
                    scores[k] = score;
                    best[k] = key; /* the table keeps the string alive */
                    break;
                }
            }
        }
    }
    if (best[0] == NULL) {
        snprintf(out, size, "no %s named '%s' in %s", singular(table), name, table);
    } else {
        snprintf(out, size, "no %s named '%s' in %s (closest: %s%s%s%s%s)", singular(table), name, table, best[0],
                 best[1] ? ", " : "", best[1] ? best[1] : "", best[2] ? ", " : "", best[2] ? best[2] : "");
    }
}

static int strict_index(lua_State *L) {
    char message[512];
    const char *table = lua_tostring(L, lua_upvalueindex(1));
    const char *name = lua_type(L, 2) == LUA_TSTRING ? lua_tostring(L, 2) : luaL_typename(L, 2);
    missing_message(L, 1, table, name, message, sizeof(message));
    return luaL_error(L, "%s", message);
}

static int strict_newindex(lua_State *L) {
    return luaL_error(L, "%s is read-only: it lists the game's own %ss", lua_tostring(L, lua_upvalueindex(1)),
                      singular(lua_tostring(L, lua_upvalueindex(1))));
}

#define REGISTRY_STRICT "skies.strict"

/* Whether `name` is a strict table this state made (the registry lists them). */
static int is_strict_table(lua_State *L, const char *name) {
    int strict = 0;
    if (lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_STRICT) == LUA_TTABLE) {
        strict = lua_getfield(L, -1, name) == LUA_TBOOLEAN;
        lua_pop(L, 1);
    }
    lua_pop(L, 1);
    return strict;
}

/* Pushes a new strict table; `label` names it in messages. */
static void make_strict(lua_State *L, const char *label) {
    lua_newtable(L);
    lua_newtable(L);
    lua_pushstring(L, label);
    lua_pushcclosure(L, strict_index, 1);
    lua_setfield(L, -2, "__index");
    lua_pushstring(L, label);
    lua_pushcclosure(L, strict_newindex, 1);
    lua_setfield(L, -2, "__newindex");
    lua_pushboolean(L, 0);
    lua_setfield(L, -2, "__metatable");
    lua_setmetatable(L, -2);
}

/* Pushes the strict table `table`, making it when it is missing. */
static void push_strict(lua_State *L, const char *table) {
    if (lua_getglobal(L, table) == LUA_TTABLE) {
        return;
    }
    lua_pop(L, 1);
    if (lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_STRICT) != LUA_TTABLE) {
        lua_pop(L, 1);
        lua_newtable(L);
        lua_pushvalue(L, -1);
        lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_STRICT);
    }
    lua_pushboolean(L, 1);
    lua_setfield(L, -2, table);
    lua_pop(L, 1);
    make_strict(L, table);
    lua_pushvalue(L, -1);
    lua_setglobal(L, table);
}

void skies_script_set_constants(lua_State *L, const char *table, const SkiesScriptConstant *constants, int count) {
    push_strict(L, table);
    for (int i = 0; i < count; i++) {
        lua_pushstring(L, constants[i].name);
        lua_pushinteger(L, (lua_Integer)constants[i].value);
        lua_rawset(L, -3);
    }
    lua_pop(L, 1);
}

#define REGISTRY_CALL_ARGUMENTS "skies.call_arguments"

void skies_script_set_call_arguments(lua_State *L, const char *object, const char *method, const double *values,
                                     int count, int none, const char *accepted) {
    char key[160];
    snprintf(key, sizeof(key), "%s%s%s", object, object[0] ? "." : "", method);
    if (lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_CALL_ARGUMENTS) != LUA_TTABLE) {
        lua_pop(L, 1);
        lua_newtable(L);
        lua_pushvalue(L, -1);
        lua_setfield(L, LUA_REGISTRYINDEX, REGISTRY_CALL_ARGUMENTS);
    }
    lua_createtable(L, count, 2);
    for (int i = 0; i < count; i++) {
        lua_pushnumber(L, (lua_Number)values[i]);
        lua_rawseti(L, -2, i + 1);
    }
    lua_pushboolean(L, none);
    lua_setfield(L, -2, "none");
    lua_pushstring(L, accepted);
    lua_setfield(L, -2, "accepted");
    lua_setfield(L, -2, key);
    lua_pop(L, 1);
}

static int valid_constant(const char *name) {
    if (!(islower((unsigned char)name[0]) || name[0] == '_')) {
        return 0;
    }
    for (const char *p = name; *p; p++) {
        if (!(islower((unsigned char)*p) || isdigit((unsigned char)*p) || *p == '_')) {
            return 0;
        }
    }
    return !skies_script_is_keyword(name);
}

int skies_script_load_constants(lua_State *L, const char *table, const char *path, const char *name) {
    if (!skies_script_compile_file(L, path, name)) {
        return 0;
    }
    if (!skies_script_call(L, 0, 1)) {
        skies_script_report(SKIES_SCRIPT_ERROR, "%s", lua_tostring(L, -1));
        lua_pop(L, 1);
        return 0;
    }
    if (!lua_istable(L, -1)) {
        skies_script_report(SKIES_SCRIPT_ERROR, "%s: a names file returns a table of name = number", name);
        lua_pop(L, 1);
        return 0;
    }
    push_strict(L, table);
    lua_pushnil(L);
    while (lua_next(L, -3) != 0) {
        if (lua_type(L, -2) != LUA_TSTRING || !lua_isinteger(L, -1) || !valid_constant(lua_tostring(L, -2))) {
            skies_script_report(SKIES_SCRIPT_ERROR, "%s: every entry is name = integer, the name in lower case", name);
            lua_pop(L, 4);
            return 0;
        }
        lua_pushvalue(L, -2);
        lua_insert(L, -2);
        lua_rawset(L, -4);
    }
    lua_pop(L, 2);
    return 1;
}

/* --------------------------------------------------------------------------- */
/* The load-time check of constant references */

static int is_name_start(char c) { return isalpha((unsigned char)c) || c == '_'; }
static int is_name_char(char c) { return isalnum((unsigned char)c) || c == '_'; }

/* The level of a long bracket starting at s[i] ('[' then '='s then '['), or -1. */
static int long_bracket(const char *s, size_t n, size_t i) {
    size_t j = i + 1;
    int level = 0;
    if (i >= n || s[i] != '[') {
        return -1;
    }
    while (j < n && s[j] == '=') {
        level++;
        j++;
    }
    return j < n && s[j] == '[' ? level : -1;
}

/* Skips a long string or comment opened at s[i] with `level`; returns the index after it. */
static size_t skip_long(const char *s, size_t n, size_t i, int level, int *line) {
    i += (size_t)level + 2;
    while (i < n) {
        if (s[i] == '\n') {
            (*line)++;
        } else if (s[i] == ']') {
            size_t j = i + 1;
            int k = 0;
            while (j < n && s[j] == '=') {
                k++;
                j++;
            }
            if (k == level && j < n && s[j] == ']') {
                return j + 1;
            }
        }
        i++;
    }
    return n;
}

/* Skips spaces and newlines from s[i], counting lines; returns the index after them. */
static size_t skip_space(const char *s, size_t n, size_t i, int *line) {
    while (i < n && isspace((unsigned char)s[i])) {
        if (s[i] == '\n') {
            (*line)++;
        }
        i++;
    }
    return i;
}

/* A plain number at s[i] (digits, maybe a point and more digits, or 0x and hex digits);
 * its end, or i. */
static size_t plain_number(const char *s, size_t n, size_t i, double *value) {
    size_t j = i;
    char text[64];
    if (i + 1 < n && s[i] == '0' && (s[i + 1] == 'x' || s[i + 1] == 'X')) {
        j = i + 2;
        while (j < n && isxdigit((unsigned char)s[j])) {
            j++;
        }
        if (j == i + 2 || j - i >= sizeof(text) || (j < n && (is_name_char(s[j]) || s[j] == '.'))) {
            return i;
        }
        snprintf(text, sizeof(text), "%.*s", (int)(j - i - 2), s + i + 2);
        *value = (double)strtoull(text, NULL, 16);
        return j;
    }
    while (j < n && isdigit((unsigned char)s[j])) {
        j++;
    }
    if (j > i && j < n && s[j] == '.' && (j + 1 >= n || s[j + 1] != '.')) {
        j++;
        while (j < n && isdigit((unsigned char)s[j])) {
            j++;
        }
    }
    if (j == i || j - i >= sizeof(text) || (j < n && (is_name_char(s[j]) || s[j] == '.'))) {
        return i; /* none, or 0x1F, 1e3, 1.5.: not a plain number */
    }
    snprintf(text, sizeof(text), "%.*s", (int)(j - i), s + i);
    *value = strtod(text, NULL);
    return j;
}

/*
 * The call after a name ending at s[i] (`word`, not after '.' or ':'): `word(...)` or
 * `word.method(...)`. When the function takes only certain numbers
 * (skies_script_set_call_arguments) and the call gives a plain number or nothing, the
 * number must be one of them. Reports and returns 0 when it is not.
 */
static int check_call_argument(lua_State *L, const char *s, size_t n, size_t i, int line, const char *word,
                               const char *chunk) {
    char key[160], given[64];
    size_t j, open;
    int at = line, ok, none;
    double value = 0.0, divisor;

    j = skip_space(s, n, i, &at);
    if (j < n && s[j] == '.' && (j + 1 >= n || s[j + 1] != '.')) {
        size_t start = skip_space(s, n, j + 1, &at);
        size_t end = start;
        while (end < n && is_name_char(s[end])) {
            end++;
        }
        if (end == start || end - start >= 64) {
            return 1;
        }
        snprintf(key, sizeof(key), "%s.%.*s", word, (int)(end - start), s + start);
        j = skip_space(s, n, end, &at);
    } else {
        snprintf(key, sizeof(key), "%s", word);
    }
    if (j >= n || s[j] != '(') {
        return 1;
    }
    open = skip_space(s, n, j + 1, &at);
    j = open;
    if (j < n && s[j] == ')') {
        none = 1;
        snprintf(given, sizeof(given), "no argument");
    } else {
        int negative = 0;
        size_t end;
        none = 0;
        if (j < n && s[j] == '-') {
            negative = 1;
            j = skip_space(s, n, j + 1, &at);
        }
        end = plain_number(s, n, j, &value);
        if (end == j) {
            return 1;
        }
        j = skip_space(s, n, end, &at);
        if (j < n && s[j] == '/' && (j + 1 >= n || s[j + 1] != '/')) {
            size_t denominator = skip_space(s, n, j + 1, &at);
            end = plain_number(s, n, denominator, &divisor);
            if (end == denominator) {
                return 1;
            }
            value /= divisor;
            j = skip_space(s, n, end, &at);
        }
        if (j >= n || s[j] != ')') {
            return 1; /* more than a plain number: left to run */
        }
        if (negative) {
            value = -value;
        }
        snprintf(given, sizeof(given), "%.*s", (int)(j - open), s + open);
        for (char *p = given; *p; p++) {
            if (*p == '\n' || *p == '\r' || *p == '\t') {
                *p = ' ';
            }
        }
    }
    if (lua_getfield(L, LUA_REGISTRYINDEX, REGISTRY_CALL_ARGUMENTS) != LUA_TTABLE) {
        lua_pop(L, 1);
        return 1;
    }
    if (lua_getfield(L, -1, key) != LUA_TTABLE) {
        lua_pop(L, 2);
        return 1;
    }
    if (none) {
        lua_getfield(L, -1, "none");
        ok = lua_toboolean(L, -1);
        lua_pop(L, 1);
    } else {
        ok = 0;
        for (lua_Integer k = 1; !ok; k++) {
            int type = lua_rawgeti(L, -1, k);
            if (type == LUA_TNUMBER) {
                ok = lua_tonumber(L, -1) == (lua_Number)value;
            }
            lua_pop(L, 1);
            if (type != LUA_TNUMBER) {
                break;
            }
        }
    }
    if (!ok) {
        lua_getfield(L, -1, "accepted");
        skies_script_report(SKIES_SCRIPT_ERROR, "%s:%d: %s takes %s, not %s", chunk, line, key, lua_tostring(L, -1),
                            given);
        lua_pop(L, 1);
    }
    lua_pop(L, 2);
    return ok;
}

static int check_references(lua_State *L, const char *s, size_t n, const char *chunk) {
    size_t i = 0;
    int line = 1;
    char previous = 0; /* the last significant token's kind: '.', ':', 'a' (a name), 'o' (other) */

    while (i < n) {
        char c = s[i];
        if (c == '\n') {
            line++;
            i++;
        } else if (isspace((unsigned char)c)) {
            i++;
        } else if (c == '-' && i + 1 < n && s[i + 1] == '-') {
            int level = long_bracket(s, n, i + 2);
            if (level >= 0) {
                i = skip_long(s, n, i + 2, level, &line);
            } else {
                while (i < n && s[i] != '\n') {
                    i++;
                }
            }
        } else if (c == '"' || c == '\'') {
            i++;
            while (i < n && s[i] != c) {
                if (s[i] == '\\' && i + 1 < n) {
                    i++;
                }
                if (s[i] == '\n') {
                    line++;
                }
                i++;
            }
            i++;
            previous = 'o';
        } else if (c == '[' && long_bracket(s, n, i) >= 0) {
            i = skip_long(s, n, i, long_bracket(s, n, i), &line);
            previous = 'o';
        } else if (is_name_start(c)) {
            size_t start = i;
            char word[64];
            while (i < n && is_name_char(s[i])) {
                i++;
            }
            snprintf(word, sizeof(word), "%.*s", (int)(i - start), s + start);
            if (previous != '.' && previous != ':') {
                /* Each strict table the state has (moves and spells, and any a caller set
                 * with skies_script_set_constants, such as the game tables' constants). */
                if (is_strict_table(L, word)) {
                    size_t j = i;
                    int at = line;
                    while (j < n && isspace((unsigned char)s[j])) {
                        if (s[j] == '\n') {
                            at++;
                        }
                        j++;
                    }
                    if (j < n && s[j] == '.' && (j + 1 >= n || s[j + 1] != '.')) {
                        size_t k = j + 1, name_start;
                        char name[64];
                        while (k < n && isspace((unsigned char)s[k])) {
                            if (s[k] == '\n') {
                                at++;
                            }
                            k++;
                        }
                        name_start = k;
                        while (k < n && is_name_char(s[k])) {
                            k++;
                        }
                        snprintf(name, sizeof(name), "%.*s", (int)(k - name_start), s + name_start);
                        push_strict(L, word);
                        lua_pushstring(L, name);
                        if (lua_rawget(L, -2) == LUA_TNIL) {
                            char message[512];
                            lua_pop(L, 1);
                            missing_message(L, -1, word, name, message, sizeof(message));
                            lua_pop(L, 1);
                            skies_script_report(SKIES_SCRIPT_ERROR, "%s:%d: %s", chunk, at, message);
                            return 0;
                        }
                        lua_pop(L, 2);
                    }
                }
                /* A call to a function that takes only certain numbers. */
                if (!check_call_argument(L, s, n, i, line, word, chunk)) {
                    return 0;
                }
            }
            previous = 'a';
        } else if (isdigit((unsigned char)c)) {
            while (i < n && (is_name_char(s[i]) || s[i] == '.' ||
                             ((s[i] == '+' || s[i] == '-') && strchr("eEpP", s[i - 1]) != NULL))) {
                i++;
            }
            previous = 'o';
        } else if (c == '.' && i + 1 < n && s[i + 1] == '.') {
            i += 2;
            previous = 'o';
        } else {
            previous = c == '.' || c == ':' ? c : 'o';
            i++;
        }
    }
    return 1;
}

/* --------------------------------------------------------------------------- */
/* Compiling and running */

int skies_script_compile(lua_State *L, const char *source, size_t length, const char *name) {
    char chunk[1100];

    if (length > 0 && source[0] == LUA_SIGNATURE[0]) {
        skies_script_report(SKIES_SCRIPT_ERROR, "%s: a precompiled chunk; scripts are Lua source", name);
        return 0;
    }
    if (!check_references(L, source, length, name)) {
        return 0;
    }
    snprintf(chunk, sizeof(chunk), "@%s", name);
    if (luaL_loadbufferx(L, source, length, chunk, "t") != LUA_OK) {
        skies_script_report(SKIES_SCRIPT_ERROR, "%s", lua_tostring(L, -1));
        lua_pop(L, 1);
        return 0;
    }
    /* Its own environment, falling back to the sandbox's globals. */
    lua_newtable(L);
    lua_newtable(L);
    lua_pushglobaltable(L);
    lua_setfield(L, -2, "__index");
    lua_setmetatable(L, -2);
    if (lua_setupvalue(L, -2, 1) == NULL) {
        lua_pop(L, 1);
    }
    return 1;
}

static char *read_whole(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    char *text;
    long size;

    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) < 0 || fseek(file, 0, SEEK_SET) != 0) {
        fclose(file);
        return NULL;
    }
    text = malloc((size_t)size + 1);
    if (text == NULL || fread(text, 1, (size_t)size, file) != (size_t)size) {
        free(text);
        fclose(file);
        return NULL;
    }
    fclose(file);
    text[size] = 0;
    *length = (size_t)size;
    return text;
}

int skies_script_compile_file(lua_State *L, const char *path, const char *name) {
    size_t length;
    char *text = read_whole(path, &length);
    int compiled;

    if (text == NULL) {
        skies_script_report(SKIES_SCRIPT_ERROR, "%s: cannot read %s", name, path);
        return 0;
    }
    compiled = skies_script_compile(L, text, length, name);
    free(text);
    return compiled;
}

int skies_script_run_file(lua_State *L, const char *path, const char *name) {
    if (!skies_script_compile_file(L, path, name)) {
        return 0;
    }
    if (!skies_script_call(L, 0, 0)) {
        skies_script_report(SKIES_SCRIPT_ERROR, "%s", lua_tostring(L, -1));
        lua_pop(L, 1);
        return 0;
    }
    return 1;
}

/* require(name): Lua source from the scripts folder only, name.with.dots -> name/with/dots.lua. */
static int script_require(lua_State *L) {
    const char *module = luaL_checkstring(L, 1);
    ScriptState *state = state_of(L);
    char relative[512], path[1600];

    for (const char *p = module; *p; p++) {
        if (!is_name_char(*p) && *p != '.') {
            return luaL_error(L, "require: '%s' is not a module name (letters, digits, _ and .)", module);
        }
    }
    if (state->root[0] == 0) {
        return luaL_error(L, "require: no scripts folder");
    }
    lua_getfield(L, LUA_REGISTRYINDEX, "skies.loaded");
    if (lua_getfield(L, -1, module) != LUA_TNIL) {
        return 1;
    }
    lua_pop(L, 1);
    snprintf(relative, sizeof(relative), "%s.lua", module);
    for (char *p = relative; *p && strcmp(p, ".lua") != 0; p++) {
        if (*p == '.') {
            *p = '/';
        }
    }
    snprintf(path, sizeof(path), "%s/%s", state->root, relative);
    if (!skies_script_compile_file(L, path, relative)) {
        return luaL_error(L, "require: cannot load '%s' (see the error above)", module);
    }
    lua_call(L, 0, 1);
    if (lua_isnil(L, -1)) {
        lua_pop(L, 1);
        lua_pushboolean(L, 1);
    }
    lua_pushvalue(L, -1);
    lua_setfield(L, -3, module);
    return 1;
}

static int script_print(lua_State *L) {
    luaL_Buffer buffer;
    int count = lua_gettop(L);
    luaL_buffinit(L, &buffer);
    for (int i = 1; i <= count; i++) {
        luaL_tolstring(L, i, NULL);
        luaL_addvalue(&buffer);
        if (i < count) {
            luaL_addchar(&buffer, '\t');
        }
    }
    luaL_pushresult(&buffer);
    skies_script_report(SKIES_SCRIPT_INFO, "%s", lua_tostring(L, -1));
    return 0;
}

lua_State *skies_script_open(const char *root) {
    static const char *const removed[] = {"dofile", "loadfile", "load", "collectgarbage", NULL};
    ScriptState *state = calloc(1, sizeof(ScriptState));
    lua_State *L;

    if (state == NULL) {
        return NULL;
    }
    if (root != NULL) {
        snprintf(state->root, sizeof(state->root), "%s", root);
    }
    L = lua_newstate(allocate, state);
    if (L == NULL) {
        free(state);
        return NULL;
    }
    lua_sethook(L, count_hook, LUA_MASKCOUNT, HOOK_EVERY);

    luaL_requiref(L, LUA_GNAME, luaopen_base, 1);
    luaL_requiref(L, LUA_STRLIBNAME, luaopen_string, 1);
    luaL_requiref(L, LUA_TABLIBNAME, luaopen_table, 1);
    luaL_requiref(L, LUA_MATHLIBNAME, luaopen_math, 1);
    luaL_requiref(L, LUA_UTF8LIBNAME, luaopen_utf8, 1);
    lua_pop(L, 5);

    for (int i = 0; removed[i] != NULL; i++) {
        lua_pushnil(L);
        lua_setglobal(L, removed[i]);
    }
    lua_getglobal(L, LUA_MATHLIBNAME);
    lua_pushnil(L);
    lua_setfield(L, -2, "random");
    lua_pushnil(L);
    lua_setfield(L, -2, "randomseed");
    lua_pop(L, 1);
    lua_getglobal(L, LUA_STRLIBNAME);
    lua_pushnil(L);
    lua_setfield(L, -2, "dump");
    lua_pop(L, 1);
    lua_pushcfunction(L, script_print);
    lua_setglobal(L, "print");
    lua_pushcfunction(L, script_require);
    lua_setglobal(L, "require");
    lua_newtable(L);
    lua_setfield(L, LUA_REGISTRYINDEX, "skies.loaded");
    for (int t = 0; skies_script_constant_tables[t] != NULL; t++) {
        push_strict(L, skies_script_constant_tables[t]);
        lua_pop(L, 1);
    }
    return L;
}

void skies_script_close(lua_State *L) {
    ScriptState *state;
    if (L == NULL) {
        return;
    }
    state = state_of(L);
    lua_close(L);
    free(state);
}

/* --------------------------------------------------------------------------- */
/* Mods and file names */

void skies_script_add_file_constant(lua_State *L, const char *path) {
    char folder[64], name[64], label[160];
    const char *slash = strchr(path, '/');
    if (slash == NULL || (size_t)(slash - path) >= sizeof(folder) || strlen(slash + 1) >= sizeof(name) ||
        strchr(slash + 1, '/') != NULL) {
        return;
    }
    snprintf(folder, sizeof(folder), "%.*s", (int)(slash - path), path);
    snprintf(name, sizeof(name), "%s", slash + 1);
    if (!valid_constant(folder) || !valid_constant(name)) {
        return;
    }
    push_strict(L, "files");
    lua_pushstring(L, folder);
    if (lua_rawget(L, -2) != LUA_TTABLE) {
        lua_pop(L, 1);
        snprintf(label, sizeof(label), "files.%s", folder);
        make_strict(L, label);
        lua_pushstring(L, folder);
        lua_pushvalue(L, -2);
        lua_rawset(L, -4);
    }
    lua_pushstring(L, name);
    lua_pushstring(L, path);
    lua_rawset(L, -3);
    lua_pop(L, 2);
}

typedef struct ModList {
    char (*names)[64];
    int count, max;
    const char *mods; /* <dir>/mods */
} ModList;

int skies_script_mod_starts_off(const char *folder) {
    char path[1200], line[256];
    FILE *file;
    int off = 0;
    snprintf(path, sizeof(path), "%s/mod.txt", folder);
    file = fopen(path, "rb");
    if (file == NULL) {
        return 0;
    }
    while (!off && fgets(line, sizeof(line), file) != NULL) {
        char value[64];
        off = sscanf(line, " starts : %63s", value) == 1 && strcmp(value, "off") == 0;
    }
    fclose(file);
    return off;
}

int skies_script_mod_language(const char *folder, char *code, size_t code_size, char *name, size_t name_size) {
    char path[1200], line[256], found[17];
    FILE *file;
    int is = 0;
    snprintf(path, sizeof(path), "%s/mod.txt", folder);
    file = fopen(path, "rb");
    if (file == NULL) {
        return 0;
    }
    while (!is && fgets(line, sizeof(line), file) != NULL) {
        int after = 0;
        char *start = line, *end;
        if (strncmp(start, "\xEF\xBB\xBF", 3) == 0) {
            start += 3; /* the mark some editors start a file with */
        }
        if (sscanf(start, " language : %16[a-z0-9-]%n", found, &after) != 1 || strlen(found) < 2 ||
            strlen(found) > 15 || (start[after] != 0 && !isspace((unsigned char)start[after]))) {
            continue;
        }
        is = 1;
        for (start += after; isspace((unsigned char)*start); start++) {
        }
        for (end = start + strlen(start); end > start && isspace((unsigned char)end[-1]); *--end = 0) {
        }
        if (code != NULL) {
            snprintf(code, code_size, "%s", found);
        }
        if (name != NULL) {
            snprintf(name, name_size, "%s", *start != 0 ? start : found);
        }
    }
    fclose(file);
    return is;
}

static char chosen_language[64];

void skies_script_choose_language(const char *mod) {
    snprintf(chosen_language, sizeof(chosen_language), "%s", mod != NULL ? mod : "");
}

/* Adds a mod to the list, or says why it cannot: a mod left out without a word is a mod
 * whose changes the player thinks are in the game. */
static void add_mod(ModList *list, const char *name) {
    char folder[1200];
    snprintf(folder, sizeof(folder), "%s/%s", list->mods, name);
    if (skies_script_mod_language(folder, NULL, 0, NULL, 0)) {
        return; /* add_language_mod has the chosen one */
    }
    if (strlen(name) >= 64) {
        skies_script_report(SKIES_SCRIPT_WARNING, "mods/%s: a mod's folder name must be under 64 characters; "
                                                  "skipped", name);
    } else if (list->count >= list->max) {
        skies_script_report(SKIES_SCRIPT_WARNING, "mods/%s: more than %d mods; skipped", name, list->max);
    } else {
        snprintf(list->names[list->count++], 64, "%s", name);
    }
}

static void add_mod_folder(void *context, const char *name) {
    ModList *list = context;
    char folder[1200];
    if (name[0] == '.' || name[0] == '_') {
        return;
    }
    snprintf(folder, sizeof(folder), "%s/%s", list->mods, name);
    if (skies_script_mod_starts_off(folder)) {
        return;
    }
    add_mod(list, name);
}

/* The chosen language's mod, after the others. */
static int add_language_mod(ModList *list) {
    char folder[1200];
    snprintf(folder, sizeof(folder), "%s/%s", list->mods, chosen_language);
    if (chosen_language[0] != 0 && skies_script_is_folder(folder)) {
        if (list->count == list->max) {
            list->count--;
            skies_script_report(SKIES_SCRIPT_WARNING, "mods/%s: more than %d mods; skipped for the language's",
                                list->names[list->count], list->max);
        }
        snprintf(list->names[list->count++], 64, "%s", chosen_language);
    }
    return list->count;
}

int skies_script_mods(const char *dir, char (*names)[64], int max) {
    char mods[1200];
    ModList list = {names, 0, max, mods};
    char path[1200], line[256];
    FILE *order;

    snprintf(mods, sizeof(mods), "%s/mods", dir);
    snprintf(path, sizeof(path), "%s/mods/load_order.txt", dir);
    order = fopen(path, "rb");
    if (order == NULL) {
        snprintf(path, sizeof(path), "%s/mods", dir);
        skies_script_list_folders(path, add_mod_folder, &list);
        return add_language_mod(&list);
    }
    while (fgets(line, sizeof(line), order) != NULL) {
        char *start = line, *end;
        while (*start == ' ' || *start == '\t') {
            start++;
        }
        end = start + strlen(start);
        while (end > start && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' ' || end[-1] == '\t')) {
            *--end = 0;
        }
        if (*start == 0 || *start == '#') {
            continue;
        }
        snprintf(path, sizeof(path), "%s/mods/%s", dir, start);
        if (strchr(start, '/') != NULL || strchr(start, '\\') != NULL || strcmp(start, "..") == 0 ||
            !skies_script_is_folder(path)) {
            skies_script_report(SKIES_SCRIPT_WARNING, "mods/load_order.txt names '%s', which is not a folder in mods/; "
                                                      "skipped", start);
            continue;
        }
        add_mod(&list, start);
    }
    fclose(order);
    return add_language_mod(&list);
}
