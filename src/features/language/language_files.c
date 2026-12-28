/*
 * A language mod's text files as text (language_files.h).
 */

#include "language_files.h"

#include <stdio.h>
#include <string.h>

void skies_language_put_string(FsBuffer *out, const char *text) {
    const size_t length = strlen(text);
    const unsigned char *p;
    int plain = length != 0 && text[length - 1] != ']' && strstr(text, "]]") == NULL;
    for (p = (const unsigned char *)text; *p != 0; p++) {
        plain = plain && *p >= 0x20 && *p != 0x7F;
    }
    if (plain) {
        fs_buffer_printf(out, "[[%s]]", text);
    } else {
        skies_language_put_quoted(out, text);
    }
}

void skies_language_put_quoted(FsBuffer *out, const char *text) {
    const unsigned char *p;
    fs_buffer_add(out, "\"", 1);
    for (p = (const unsigned char *)text; *p != 0; p++) {
        if (*p == '\\' || *p == '"') {
            fs_buffer_printf(out, "\\%c", *p);
        } else if (*p < 0x20 || *p == 0x7F) {
            fs_buffer_printf(out, "\\x%02X", *p);
        } else {
            fs_buffer_add(out, p, 1);
        }
    }
    fs_buffer_add(out, "\"", 1);
}

const char *skies_language_split(const char *message, char *speaker, size_t size) {
    static const char open[] = "\\h(\xC2\xAB", close[] = "\xC2\xBB)";
    const char *start = message + sizeof(open) - 1, *end;
    size_t i;
    speaker[0] = 0;
    if (strncmp(message, open, sizeof(open) - 1) != 0) {
        return message;
    }
    end = strstr(start, close);
    if (end == NULL || end == start || (size_t)(end - start) >= size || memchr(start, '\\', (size_t)(end - start))) {
        return message;
    }
    for (i = 0; start + i < end; i++) {
        speaker[i] = start[i] == 0x7F ? ' ' : start[i];
    }
    speaker[i] = 0;
    return end + sizeof(close) - 1;
}

int skies_language_line_problem(const char *text, char *out, size_t size) {
    int line = 1, letters = 0;
    const char *p = text;
    out[0] = 0;
    for (;;) {
        const int code = p[0] == '\\' ? p[1] : 0;
        if (*p == 0 || code == 'n' || code == 'e' || code == 'c') {
            if (letters > SKIES_DIALOGUE_LETTERS) {
                snprintf(out, size, "line %d has %d letters; a line of the box holds %d", line, letters,
                         SKIES_DIALOGUE_LETTERS);
                return 1;
            }
            if (*p == 0) {
                break;
            }
            if (code == 'e' && p[2] != 0) {
                snprintf(out, size, "text after \\e, the end of the message, is never shown");
                return 1;
            }
            line = code == 'c' ? 1 : line + (code == 'n');
            letters = 0;
            p += 2;
        } else if (code == 'h' || code == 'a' || code == 'p' || code == 's' || code == 'w') {
            /* the name, a pause, a colour, a speed and the fade times, each with its values */
            p += code == 'w' && p[2] != 0 ? 3 : 2;
            if (*p != '(') {
                continue;
            }
            for (; *p != 0 && *p != ')'; p++) {
            }
            p += *p != 0;
        } else if (code == 'b' || code == 'd' || code == 'u' || code == 'r' || code == 'x') {
            p += 2;
        } else if (p[0] == '\\') {
            snprintf(out, size, "\\%c is no code of the game's (\\n starts a line, \\e ends the message)", code);
            return 1;
        } else {
            letters += (*p & 0xC0) != 0x80;
            p++;
        }
        if (line > SKIES_DIALOGUE_LINES) {
            snprintf(out, size, "more than %d lines in one box", SKIES_DIALOGUE_LINES);
            return 1;
        }
    }
    return 0;
}
