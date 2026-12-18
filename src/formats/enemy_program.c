/*
 * The on-foot enemy AI program as Lua (enemy_program.h).
 */

#include "enemy_program.h"

#include "../features/scripting/script_api_generated.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint64_t skies_enemy_program_fingerprint(const short program[SKIES_PROGRAM_VALUES]) {
    uint64_t hash = 0xCBF29CE484222325ull;
    for (int i = 0; i < SKIES_PROGRAM_VALUES; i++) {
        unsigned int value = (unsigned short)program[i];
        hash = (hash ^ (value >> 8)) * 0x100000001B3ull;
        hash = (hash ^ (value & 0xFF)) * 0x100000001B3ull;
    }
    return hash;
}

uint64_t skies_enemy_record_fingerprint(const unsigned char record[SKIES_ENEMY_RECORD_SIZE]) {
    uint64_t hash = 0xCBF29CE484222325ull;
    for (int i = 0; i < SKIES_ENEMY_RECORD_SIZE; i++) {
        hash = (hash ^ record[i]) * 0x100000001B3ull;
    }
    return hash;
}

int skies_enemy_record_where(const char *path) {
    if (strncmp(path, "battle/epevent", 14) == 0) {
        return SKIES_ENEMY_IN_EVENTS;
    }
    return strncmp(path, "battle/", 7) == 0 ? SKIES_ENEMY_IN_CONFIG : SKIES_ENEMY_IN_FIELD;
}

uint64_t skies_enemy_record_scope(uint64_t record, int where) {
    uint64_t hash = record;
    hash = (hash ^ 0x53u) * 0x100000001B3ull; /* 'S' */
    hash = (hash ^ (unsigned)(where + 1)) * 0x100000001B3ull;
    return hash;
}

uint64_t skies_enemy_record_scope_at(uint64_t record, int where, uint64_t place) {
    uint64_t hash = skies_enemy_record_scope(record, where);
    if (place == 0) {
        return hash;
    }
    hash = (hash ^ 0x48u) * 0x100000001B3ull; /* 'H' */
    for (int i = 0; i < 8; i++) {
        hash = (hash ^ ((place >> (i * 8)) & 0xFF)) * 0x100000001B3ull;
    }
    return hash;
}

uint64_t skies_enemy_file_place(const char *path) {
    uint64_t hash = 0xCBF29CE484222325ull;
    const char *end;
    while (strncmp(path, "../", 3) == 0) {
        path += 3;
    }
    while (*path == '/') {
        path++;
    }
    end = strrchr(path, '.');
    if (end == NULL || strchr(end, '/') != NULL) {
        end = path + strlen(path);
    }
    for (; path < end; path++) {
        unsigned char c = (unsigned char)*path;
        hash = (hash ^ (c >= 'A' && c <= 'Z' ? c + 32u : c)) * 0x100000001B3ull;
    }
    return hash;
}

uint64_t skies_enemy_added_place(int id) {
    char name[32];
    snprintf(name, sizeof(name), "battle/epevent#%d", id);
    return skies_enemy_file_place(name);
}

/* --------------------------------------------------------------------------- */
/* The program as a graph */

enum { NODE_UNSEEN, NODE_TEST, NODE_CHOICE, NODE_ERROR };

#define POSITIONS (SKIES_PROGRAM_STEPS + 1) /* position 64 is the end marker */

typedef struct Graph {
    const short *program;
    int kind[POSITIONS];
    int pass[POSITIONS];  /* a test's jump, resolved past always-steps */
    int fall[POSITIONS];  /* a test's next step, resolved */
    int incoming[POSITIONS];
    int entry;
    char *reason;
    size_t reason_size;
} Graph;

static int refuse(Graph *graph, const char *format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(graph->reason, graph->reason_size, format, args);
    va_end(args);
    return 0;
}

static short value(const Graph *graph, int position, int field) { return graph->program[position * 3 + field]; }

static int step_kind(const Graph *graph, int position) {
    return position == SKIES_PROGRAM_STEPS ? graph->program[SKIES_PROGRAM_VALUES - 1] : value(graph, position, 0);
}

/* Follows always-steps (test 30) from `position` to the step that does something, or -1
 * after a refusal. */
static int resolve(Graph *graph, int position) {
    for (int hops = 0; hops <= POSITIONS; hops++) {
        if (position < 0 || position > SKIES_PROGRAM_STEPS) {
            return refuse(graph, "a jump to step %d, outside the program", position + 1) - 1;
        }
        if (step_kind(graph, position) == 0 && position == SKIES_PROGRAM_STEPS) {
            return refuse(graph, "a walk past step 64 reads a test from beyond the record") - 1;
        }
        if (step_kind(graph, position) != 0 || value(graph, position, 1) != SKIES_API_TEST_ALWAYS) {
            return position;
        }
        position = value(graph, position, 2) - 1;
    }
    return refuse(graph, "always-steps that jump in a circle: the program would loop asking nothing") - 1;
}

static int visit(Graph *graph, int position) {
    int kind;

    if (graph->kind[position] != NODE_UNSEEN) {
        return 1;
    }
    kind = step_kind(graph, position);
    if (kind == 0) {
        int index = value(graph, position, 1);
        int pass, fall;
        if (index < 0 || index >= SKIES_API_TEST_COUNT) {
            return refuse(graph, "step %d calls test %d, which the table does not have", position + 1, index);
        }
        graph->kind[position] = NODE_TEST;
        pass = resolve(graph, value(graph, position, 2) - 1);
        if (pass < 0) {
            return 0;
        }
        fall = resolve(graph, position + 1);
        if (fall < 0) {
            return 0;
        }
        graph->pass[position] = pass;
        graph->fall[position] = fall;
        graph->incoming[pass]++;
        graph->incoming[fall]++;
        return visit(graph, pass) && visit(graph, fall);
    }
    if (kind == 1) {
        int picker = (unsigned char)value(graph, position, 2);
        if (position == SKIES_PROGRAM_STEPS) {
            return refuse(graph, "a walk past step 64 reads a choice from beyond the record");
        }
        if (picker != 0xFF && picker >= SKIES_API_PICKER_COUNT) {
            return refuse(graph, "step %d picks its target with picker %d, which the table does not have",
                          position + 1, picker);
        }
        graph->kind[position] = NODE_CHOICE;
        return 1;
    }
    graph->kind[position] = NODE_ERROR;
    return 1;
}

static int shared(const Graph *graph, int position) {
    if (graph->kind[position] != NODE_TEST) {
        return 0; /* a choice or the error loop is written out wherever it is reached */
    }
    return graph->incoming[position] > 1 || (position == graph->entry && graph->incoming[position] > 0);
}

/* --------------------------------------------------------------------------- */
/* Writing */

typedef struct Text {
    char *data;
    size_t length;
    size_t capacity;
    int failed;
} Text;

static void append(Text *text, const char *format, ...) {
    va_list args;
    int needed;

    if (text->failed) {
        return;
    }
    for (;;) {
        size_t room = text->capacity - text->length;
        va_start(args, format);
        needed = vsnprintf(text->data != NULL ? text->data + text->length : NULL, room, format, args);
        va_end(args);
        if (needed < 0) {
            text->failed = 1;
            return;
        }
        if ((size_t)needed < room) {
            text->length += (size_t)needed;
            return;
        }
        size_t capacity = text->capacity ? text->capacity * 2 : 4096;
        while (capacity - text->length <= (size_t)needed) {
            capacity *= 2;
        }
        char *grown = realloc(text->data, capacity);
        if (grown == NULL) {
            text->failed = 1;
            return;
        }
        text->data = grown;
        text->capacity = capacity;
    }
}

static void pad(Text *text, int spaces) { append(text, "%*s", spaces, ""); }

typedef struct Writer {
    Graph *graph;
    Text text;
    SkiesProgramNames names;
    void *context;
} Writer;

static const char *picker_lua(int picker) {
    int canonical;
    if (picker == 0xFF) {
        picker = -1;
    }
    canonical = skies_api_pickers[picker + 1].canonical;
    return skies_api_pickers[canonical + 1].lua;
}

/* The `return <action>` of a choice step, without the line break. */
static void write_choice(Writer *writer, int position) {
    int command = value(writer->graph, position, 1);
    int picker = (unsigned char)value(writer->graph, position, 2);
    const char *target = picker_lua(picker);
    int self = strcmp(target, "target.self()") == 0;
    char name[128];

    switch (command) {
    case 550:
        append(&writer->text, "return attack(%s)", target);
        return;
    case 551:
    case 552:
        append(&writer->text, "return %s(%s)", command == 551 ? "guard" : "run", self ? "" : target);
        return;
    default:
        break;
    }
    if (command >= 500) {
        if (writer->names == NULL || !writer->names(writer->context, 1, command - 500, name, sizeof(name))) {
            snprintf(name, sizeof(name), "%d", command - 500);
        }
        append(&writer->text, "return magic(%s, %s)", name, target);
    } else {
        if (writer->names == NULL || !writer->names(writer->context, 0, command, name, sizeof(name))) {
            snprintf(name, sizeof(name), "%d", command);
        }
        append(&writer->text, "return move(%s, %s)", name, target);
    }
}

static void write_node(Writer *writer, int position, int indent);

/* A branch that is one line (a call of a shared step, a choice or the error loop),
 * written without its line break; returns 0, writing nothing, for a test step written in
 * place. */
static int write_leaf(Writer *writer, int position) {
    Graph *graph = writer->graph;
    if (shared(graph, position)) {
        append(&writer->text, "return step%d()", position + 1);
        return 1;
    }
    if (graph->kind[position] == NODE_CHOICE) {
        write_choice(writer, position);
        return 1;
    }
    if (graph->kind[position] == NODE_ERROR) {
        append(&writer->text, "return stuck()");
        return 1;
    }
    return 0;
}

static void write_branch(Writer *writer, int position, int indent) {
    pad(&writer->text, indent);
    if (write_leaf(writer, position)) {
        append(&writer->text, "\n");
        return;
    }
    writer->text.length -= (size_t)indent; /* write_node pads its own lines */
    write_node(writer, position, indent);
}

/* A test step not shared: its question, where it jumps, then where it falls through. */
static void write_node(Writer *writer, int position, int indent) {
    Graph *graph = writer->graph;
    const char *question = skies_api_tests[value(graph, position, 1)].lua;
    int pass = graph->pass[position];
    size_t mark;

    pad(&writer->text, indent);
    append(&writer->text, "if %s then ", question);
    mark = writer->text.length;
    if (write_leaf(writer, pass)) {
        append(&writer->text, " end\n");
    } else {
        writer->text.length = mark - 1; /* "then\n", not "then \n" */
        append(&writer->text, "\n");
        write_node(writer, pass, indent + 2);
        pad(&writer->text, indent);
        append(&writer->text, "end\n");
    }
    write_branch(writer, graph->fall[position], indent);
}

char *skies_enemy_program_to_lua(const short program[SKIES_PROGRAM_VALUES], SkiesProgramNames names, void *context,
                                 int indent, char *reason, size_t reason_size) {
    Graph graph;
    Writer writer;
    int any = 0;

    memset(&graph, 0, sizeof(graph));
    graph.program = program;
    graph.reason = reason;
    graph.reason_size = reason_size;
    if (reason_size > 0) {
        reason[0] = 0;
    }
    graph.entry = resolve(&graph, 0);
    if (graph.entry < 0 || !visit(&graph, graph.entry)) {
        return NULL;
    }

    memset(&writer, 0, sizeof(writer));
    writer.graph = &graph;
    writer.names = names;
    writer.context = context;
    append(&writer.text, "function(self, battle, party, enemies)\n");
    for (int p = 0; p < POSITIONS; p++) {
        if (shared(&graph, p)) {
            if (!any) {
                pad(&writer.text, indent + 2);
            }
            append(&writer.text, any ? ", step%d" : "local step%d", p + 1);
            any = 1;
        }
    }
    if (any) {
        append(&writer.text, "\n\n");
        for (int p = 0; p < POSITIONS; p++) {
            if (shared(&graph, p)) {
                pad(&writer.text, indent + 2);
                append(&writer.text, "step%d = function()\n", p + 1);
                write_node(&writer, p, indent + 4);
                pad(&writer.text, indent + 2);
                append(&writer.text, "end\n\n");
            }
        }
    }
    write_branch(&writer, graph.entry, indent + 2);
    pad(&writer.text, indent);
    append(&writer.text, "end");
    if (writer.text.failed) {
        free(writer.text.data);
        snprintf(reason, reason_size, "out of memory");
        return NULL;
    }
    return writer.text.data;
}
