/* The names mods give the routes they add (mod_places.h). */

#include "mod_places.h"

#include "scripting.h"

#include <stdio.h>
#include <string.h>

#define MOD_PLACES_MAX 64

static struct {
    int route;
    char name[SKIES_MOD_PLACE_LENGTH + 1];
} places[MOD_PLACES_MAX];
static int place_count;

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

int skies_mod_places_load(const char *dir) {
    static char mods[SKIES_SCRIPT_MODS_MAX][64];
    int count, i;
    place_count = 0;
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
