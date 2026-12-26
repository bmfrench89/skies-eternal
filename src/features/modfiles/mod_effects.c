/*
 * Battle effect files from mods (mod_effects.h; fork, docs/new-moves.md part 1).
 */

#include "mod_effects.h"

#include "platform.h"
#include "scripting.h"
#include "effect_files.h"
#include "effect_merge.h"
#include "effect_script.h"
#include "../language/disc_source.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::effects"

typedef struct ModFile {
    int mod;
    char relative[256]; /* "bchara/ma0010_std" */
    char path[1400];
} ModFile;

typedef struct Listing {
    ModFile *files;
    int count, capacity;
    int mod;
} Listing;

static void list_one(void *context, const char *path, const char *relative) {
    Listing *listing = context;
    size_t n = strlen(relative);
    ModFile *file;
    if (n <= 4 || n - 4 >= sizeof(file->relative) || strlen(path) >= sizeof(file->path)) {
        return;
    }
    if (listing->count == listing->capacity) {
        int capacity = listing->capacity ? listing->capacity * 2 : 16;
        ModFile *grown = realloc(listing->files, (size_t)capacity * sizeof(*grown));
        if (grown == NULL) {
            return;
        }
        listing->files = grown;
        listing->capacity = capacity;
    }
    file = &listing->files[listing->count++];
    file->mod = listing->mod;
    snprintf(file->relative, sizeof(file->relative), "%.*s", (int)(n - 4), relative);
    snprintf(file->path, sizeof(file->path), "%s", path);
}

static char *read_text(const char *path, size_t *length) {
    FILE *file = fopen(path, "rb");
    long n;
    char *text = NULL;
    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) == 0 && (n = ftell(file)) >= 0 && fseek(file, 0, SEEK_SET) == 0 &&
        (text = malloc((size_t)n + 1)) != NULL && fread(text, 1, (size_t)n, file) == (size_t)n) {
        text[n] = 0;
        *length = (size_t)n;
    } else {
        free(text);
        text = NULL;
    }
    fclose(file);
    return text;
}

/* The disc file a scripts path names: the last '_' is the extension's dot
 * ("bchara/ma0010_std" -> "bchara/ma0010.std"). */
static int disc_name(const char *relative, char *out, size_t size) {
    const char *underscore = strrchr(relative, '_');
    const char *slash = strrchr(relative, '/');
    if (underscore == NULL || (slash != NULL && underscore < slash) || strlen(relative) >= size) {
        return 0;
    }
    snprintf(out, size, "%s", relative);
    out[underscore - relative] = '.';
    return 1;
}

/* Reads the disc's file into `base`. One the disc lacks leaves it empty, of no format: a
 * whole file of a mod's makes it new (apply). */
static int read_disc_file(SkiesDisc *disc, const char *name, SkiesEffectFile *base, char *error, size_t error_size) {
    size_t packed_length = 0, length = 0;
    unsigned char *packed = skies_disc_read(disc, name, &packed_length);
    uint8_t *data;
    int format, ok;
    memset(base, 0, sizeof(*base));
    if (packed == NULL) {
        return 1;
    }
    data = skies_effect_unpack(packed, packed_length, &length);
    free(packed);
    if (data == NULL) {
        snprintf(error, error_size, "the disc's %s does not unpack", name);
        return 0;
    }
    format = skies_effect_classify(data, length, name);
    if (format == 0 || format == SKIES_EFFECT_STAGE) {
        free(data);
        snprintf(error, error_size, "the disc's %s is %s", name,
                 format == 0 ? "not a battle effect file" : "a stage archive, which takes no patch");
        return 0;
    }
    ok = skies_effect_parse(format, data, length, base, error, error_size);
    free(data);
    return ok;
}

/* Applies one mod file to `base` (the file as the mods before it made it). */
static int apply(lua_State *L, const char *mod, const ModFile *file, SkiesEffectFile *base) {
    SkiesEffectFile read;
    char name[300], error[700], target[256];
    size_t length = 0;
    char *text = read_text(file->path, &length);
    int is_patch = 0, replaced = 0, added = 0;

    snprintf(name, sizeof(name), "effects/%s.lua", file->relative);
    if (text == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "mod %s: %s: cannot read it; left out", mod, name);
        return 0;
    }
    if (!skies_effect_mod_file_from_lua(L, text, length, name, &read, &is_patch, target, sizeof(target), error,
                                        sizeof(error))) {
        free(text);
        skies_log(SKIES_LOG_ERROR, MODULE, "mod %s: %s; left out", mod, error);
        return 0;
    }
    free(text);
    if (is_patch && strcmp(target, file->relative) != 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "mod %s: %s patches files.%s, not the file it is named for; left out", mod,
                  name, target);
        skies_effect_free(&read);
        return 0;
    }
    if (is_patch && base->format == 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "mod %s: %s: neither the disc nor a mod before this one has the file it "
                  "patches; left out", mod, name);
        skies_effect_free(&read);
        return 0;
    }
    if (!is_patch && base->format == 0) {
        if (read.format != SKIES_EFFECT_COMMANDS && read.format != SKIES_EFFECT_ACTIONS) {
            skies_log(SKIES_LOG_ERROR, MODULE, "mod %s: %s is a stage archive, which takes no new file; left out",
                      mod, name);
            skies_effect_free(&read);
            return 0;
        }
        *base = read;
        skies_log(SKIES_LOG_INFO, MODULE, "mod %s: %s makes a file the disc lacks", mod, name);
        return 1;
    }
    if (!is_patch) {
        if (read.format != base->format) {
            skies_log(SKIES_LOG_ERROR, MODULE, "mod %s: %s is another kind of file than the disc's; left out", mod,
                      name);
            skies_effect_free(&read);
            return 0;
        }
        skies_effect_free(base);
        *base = read;
        skies_log(SKIES_LOG_INFO, MODULE, "mod %s: %s stands in place of the disc's file", mod, name);
        return 1;
    }
    if (!skies_effect_merge(base, &read, &replaced, &added, error, sizeof(error))) {
        skies_log(SKIES_LOG_ERROR, MODULE, "mod %s: %s: %s; left out", mod, name, error);
        skies_effect_free(&read);
        return 0;
    }
    skies_effect_free(&read);
    skies_log(SKIES_LOG_INFO, MODULE, "mod %s: %s: %s %d replaced, %d added", mod, name,
              base->format == SKIES_EFFECT_COMMANDS ? "scenes" : "record keys", replaced, added);
    return 1;
}

int skies_mod_effects_build(const char *scripts, char (*mods)[64], int count, struct SkiesDisc *(*open_disc)(void),
                            SkiesModEffectsVisit visit, void *context) {
    Listing listing = {0};
    SkiesDisc *disc;
    lua_State *L;
    int failed = 0, i;

    for (i = 0; i < count; i++) {
        char folder[1300];
        snprintf(folder, sizeof(folder), "%s/mods/%s/effects", scripts, mods[i]);
        if (skies_script_is_folder(folder)) {
            listing.mod = i;
            skies_script_list_files(folder, ".lua", list_one, &listing);
        }
    }
    if (listing.count == 0) {
        free(listing.files);
        return 0;
    }
    disc = open_disc();
    if (disc == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%d mod effect files left out: the disc could not be opened for them",
                  listing.count);
        free(listing.files);
        return listing.count;
    }
    L = skies_effect_open();
    if (L == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "Lua does not start; %d mod effect files left out", listing.count);
        free(listing.files);
        return listing.count;
    }
    for (i = 0; i < listing.count; i++) {
        skies_script_add_file_constant(L, listing.files[i].relative);
    }
    /* Each disc file once, in the order a mod first names it; its mods in load order. */
    for (i = 0; i < listing.count; i++) {
        const char *relative = listing.files[i].relative;
        char name[260], error[700], disc_path[264];
        SkiesEffectFile base;
        int seen = 0, changed = 0, last = -1, j;
        uint8_t *built;
        size_t length = 0;

        for (j = 0; j < i && !seen; j++) {
            seen = strcmp(listing.files[j].relative, relative) == 0;
        }
        if (seen) {
            continue;
        }
        if (!disc_name(relative, name, sizeof(name))) {
            skies_log(SKIES_LOG_ERROR, MODULE, "mod %s: effects/%s.lua names no disc file; left out",
                      mods[listing.files[i].mod], relative);
            failed++;
            continue;
        }
        if (!read_disc_file(disc, name, &base, error, sizeof(error))) {
            for (j = i; j < listing.count; j++) {
                if (strcmp(listing.files[j].relative, relative) == 0) {
                    skies_log(SKIES_LOG_ERROR, MODULE, "mod %s: effects/%s.lua: %s; left out",
                              mods[listing.files[j].mod], relative, error);
                    failed++;
                }
            }
            continue;
        }
        for (j = i; j < listing.count; j++) {
            if (strcmp(listing.files[j].relative, relative) != 0) {
                continue;
            }
            if (apply(L, mods[listing.files[j].mod], &listing.files[j], &base)) {
                changed = 1;
                last = listing.files[j].mod;
            } else {
                failed++;
            }
        }
        if (!changed) {
            skies_effect_free(&base);
            continue;
        }
        built = skies_effect_build(&base, &length, error, sizeof(error));
        skies_effect_free(&base);
        if (built == NULL) {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s as the mods change it does not build (%s); the disc's stands", name,
                      error);
            failed++;
            continue;
        }
        snprintf(disc_path, sizeof(disc_path), "/%s", name);
        visit(context, last, disc_path, built, length);
    }
    skies_script_close(L);
    free(listing.files);
    return failed;
}
