/* The names mods give the routes they add (mod_places.h). */

#include "mod_places.h"

#include "scripting.h"

#include <stdio.h>
#include <string.h>

#define MOD_PLACES_MAX 64
#define MOD_NOTES_MAX 256

static struct {
    int route;
    char name[SKIES_MOD_PLACE_LENGTH + 1];
} places[MOD_PLACES_MAX];
static int place_count;
static SkiesModNote notes[MOD_NOTES_MAX];
static int note_count;

/* The printable ASCII start of `text`, without trailing spaces. */
static void copy_name(char *out, size_t size, const char *text) {
    size_t i;
    for (i = 0; i + 1 < size && text[i] != 0; i++) {
        unsigned char c = (unsigned char)text[i];
        if (c < 0x20 || c > 0x7E) {
            break;
        }
        out[i] = (char)c;
    }
    while (i > 0 && out[i - 1] == ' ') {
        i--;
    }
    out[i] = 0;
}

/* The rooms a word such as "b-i" or "ajz" names, a bit each; 0 when it is no such word. */
static unsigned int rooms_of(const char *word) {
    unsigned int rooms = 0;
    while (*word != 0) {
        char first = *word++, last = first;
        if (word[0] == '-' && word[1] != 0) {
            last = word[1];
            word += 2;
        }
        if (first < 'a' || last > 'z' || last < first) {
            return 0;
        }
        for (; first <= last; first++) {
            rooms |= 1u << (first - 'a');
        }
    }
    return rooms;
}

/* A `note:` line (mod_places.h), when `line` is one. */
static void read_note(const char *line) {
    SkiesModNote note = {.flag = -1};
    char rooms[32];
    unsigned int flag;
    int at = 0, more = 0;
    if (note_count == MOD_NOTES_MAX || sscanf(line, " note : %d %31s %n", &note.route, rooms, &at) != 2 || at == 0) {
        return;
    }
    if (strncmp(line + at, "0x", 2) == 0) {
        if (sscanf(line + at, "%x %n", &flag, &more) != 1 || more == 0 || flag >= 0xD58 * 8) {
            return;
        }
        note.flag = (int)flag;
    }
    note.rooms = rooms_of(rooms);
    copy_name(note.text, sizeof(note.text), line + at + more);
    if (note.rooms != 0 && note.text[0] != 0) {
        notes[note_count++] = note;
    }
}

int skies_mod_places_load(const char *dir) {
    static char mods[SKIES_SCRIPT_MODS_MAX][64];
    int count, i;
    place_count = 0;
    note_count = 0;
    if (dir == NULL) {
        return 0;
    }
    count = skies_script_mods(dir, mods, SKIES_SCRIPT_MODS_MAX);
    for (i = 0; i < count; i++) {
        char path[1300], line[160];
        FILE *file;
        snprintf(path, sizeof(path), "%s/mods/%s/mod.txt", dir, mods[i]);
        file = fopen(path, "r");
        if (file == NULL) {
            continue;
        }
        while (fgets(line, sizeof(line), file) != NULL) {
            char name[sizeof(places[0].name)];
            int route, at = 0, j;
            read_note(line);
            if (sscanf(line, " place : %d %n", &route, &at) != 1 || at == 0) {
                continue;
            }
            copy_name(name, sizeof(name), line + at);
            if (name[0] == 0) {
                continue;
            }
            /* A route named before takes the later name in its own entry, so the table
             * fills only with routes, and a later mod's name is never dropped for one. */
            for (j = 0; j < place_count && places[j].route != route; j++) {
            }
            if (j == place_count) {
                if (place_count == MOD_PLACES_MAX) {
                    continue;
                }
                place_count++;
            }
            places[j].route = route;
            memcpy(places[j].name, name, sizeof(name));
        }
        fclose(file);
    }
    return place_count;
}

const char *skies_mod_place(int route) {
    for (int i = 0; i < place_count; i++) {
        if (places[i].route == route) {
            return places[i].name;
        }
    }
    return NULL;
}

int skies_mod_notes(int route, int letter, const SkiesModNote **out, int most) {
    int count = 0;
    if (letter < 'a' || letter > 'z') {
        return 0;
    }
    for (int i = 0; i < note_count && count < most; i++) {
        if (notes[i].route == route && ((notes[i].rooms >> (letter - 'a')) & 1u) != 0) {
            out[count++] = &notes[i];
        }
    }
    return count;
}
