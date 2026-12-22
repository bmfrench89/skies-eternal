/* Edits of a field script's Lua by line (script_edits.h). */

#include "script_edits.h"

#include <stdio.h>
#include <string.h>

static int starts_with(const char *at, const char *end, const char *want) {
    size_t n = strlen(want);
    return (size_t)(end - at) >= n && memcmp(at, want, n) == 0;
}

/* The function's name when [at, end) is the line that opens it ("function NAME()"), copied
 * into `name`; a `local function` too, since no edit is in one and it ends the last. */
static int opens_function(const char *at, const char *end, char *name, size_t size) {
    if (starts_with(at, end, "local ")) {
        at += strlen("local ");
    }
    if (!starts_with(at, end, "function ")) {
        return 0;
    }
    at += strlen("function ");
    size_t n = 0;
    while (at + n < end && at[n] != '(') {
        n++;
    }
    if (n >= size) {
        n = size - 1;
    }
    memcpy(name, at, n);
    name[n] = 0;
    return 1;
}

int skies_script_edit(const ScriptEdit *edits, size_t count, const char *lua, size_t length, FsBuffer *out,
                      char *error, size_t size) {
    const char *limit = lua + length;
    char function[64] = "";
    int found[SCRIPT_EDITS_MAX] = {0};

    out->length = 0;
    if (count > SCRIPT_EDITS_MAX) {
        snprintf(error, size, "%zu edits, more than %d", count, SCRIPT_EDITS_MAX);
        return 0;
    }
    for (const char *at = lua; at < limit;) {
        const char *newline = memchr(at, '\n', (size_t)(limit - at));
        const char *end = newline != NULL ? newline : limit;
        const char *next = newline != NULL ? newline + 1 : limit;
        const char *text = at;
        int replaced = 0;

        if (*at != ' ') {
            opens_function(at, end, function, sizeof(function));
        }
        while (text < end && *text == ' ') {
            text++;
        }
        /* The edits of this line; a script has a few thousand lines and a table a few dozen. */
        int matches[SCRIPT_EDITS_MAX];
        for (size_t i = 0; i < count; i++) {
            matches[i] = strcmp(edits[i].function, function) == 0 && starts_with(text, end, edits[i].line);
            found[i] += matches[i];
            if (matches[i] && edits[i].place != EDIT_AFTER) {
                fs_buffer_add(out, edits[i].added, strlen(edits[i].added));
                replaced |= edits[i].place == EDIT_REPLACE;
            }
        }
        if (!replaced) {
            fs_buffer_add(out, at, (size_t)(next - at));
        }
        for (size_t i = 0; i < count; i++) {
            if (matches[i] && edits[i].place == EDIT_AFTER) {
                fs_buffer_add(out, edits[i].added, strlen(edits[i].added));
            }
        }
        at = next;
    }
    for (size_t i = 0; i < count; i++) {
        if (found[i] != 1) {
            snprintf(error, size, "%s has the line \"%s\" %d times, not once", edits[i].function, edits[i].line,
                     found[i]);
            return 0;
        }
    }
    return 1;
}
