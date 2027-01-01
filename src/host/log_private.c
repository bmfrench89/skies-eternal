#include "log_private.h"

#include <ctype.h>
#include <string.h>

static const char picked[] = "content://";

static int starts(const char *at, const char *with) { return strncmp(at, with, strlen(with)) == 0; }

static int storage(const char *at) { return starts(at, "/storage/") || starts(at, "/sdcard/"); }

typedef struct {
    char *out;
    size_t size;
    size_t used;
} Writer;

static void put(Writer *to, const char *text, size_t length) {
    size_t room = to->size - 1 - to->used;
    if (length > room) {
        length = room;
    }
    memcpy(to->out + to->used, text, length);
    to->used += length;
}

/* A picked document's address, which holds no spaces: only its extension is kept. */
static const char *put_picked(Writer *to, const char *at) {
    const char *end = at + strcspn(at, " \t\r\n\"'<>)");
    const char *dot;
    while (end > at && strchr(":;,.", end[-1]) != NULL) {
        end--; /* the sentence's, not the address's */
    }
    dot = end;
    while (dot > at && isalnum((unsigned char)dot[-1])) {
        dot--;
    }
    put(to, "(picked file)", 13);
    if (dot > at && dot[-1] == '.' && end - dot >= 1 && end - dot <= 8) {
        put(to, dot - 1, (size_t)(end - dot) + 1);
    }
    return end;
}

static const char *put_storage(Writer *to, const char *at) {
    static const char files[] = "/files/";
    const char *end = at + 1;
    const char *name = at;
    const char *app;
    while (*end != '\0' && *end != '\n' && *end != '"' && !storage(end) && !starts(end, picked)) {
        end++;
    }
    /* The app's own folder: what is in it is the port's. */
    app = strstr(at, "/Android/data/");
    if (app != NULL && app < end) {
        const char *inside = strstr(app, files);
        if (inside != NULL && inside < end) {
            put(to, "(app)/", 6);
            return inside + sizeof(files) - 1;
        }
    }
    for (const char *c = at; c < end; c++) {
        if (*c == '/') {
            name = c + 1;
        }
    }
    put(to, "(storage)/", 10);
    return name;
}

void skies_log_private(char *out, size_t size, const char *line) {
    Writer to = {out, size, 0};
    if (size == 0) {
        return;
    }
    while (*line != '\0') {
        if (starts(line, picked)) {
            line = put_picked(&to, line);
        } else if (storage(line)) {
            line = put_storage(&to, line);
        } else {
            put(&to, line, 1);
            line++;
        }
    }
    out[to.used] = '\0';
}
