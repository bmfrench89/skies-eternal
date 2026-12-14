/*
 * The mods the game ships (docs/modding/disc-mods.md "Bundled mods").
 *
 * assets/mods/<mod>/ is built into the program (cmake/EmbedFolder.cmake writes
 * generated/bundled_mods.c) and written into the scripts folder's mods/<mod> when that
 * folder has no such mod, or has another version of it (the `version:` line of each
 * mod.txt). A bundled mod.txt says `starts: off`, so a mod arrives turned off: the
 * player turns it on in the launcher, or lists it in mods/load_order.txt
 * (skies_script_mods).
 *
 * An older copy is moved aside to mods/_<mod>-<its version> rather than overwritten,
 * since the bundled mods double as the modding tutorial and a player may have edited one
 * (a folder starting with '_' never loads). The new copy is written into a folder of this
 * process's own and renamed into place, so two copies of the game starting at once (the
 * replay suite) never read a half-written mod.
 */

#include "platform.h"
#include "scripting.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define MODULE "skies::mods"

/* generated/bundled_mods.c defines the same: {path under assets/mods, bytes, size}, in
 * path order, ending with {0, 0, 0}. */
typedef struct SkiesEmbeddedFile {
    const char *path;
    const unsigned char *data;
    unsigned long size;
} SkiesEmbeddedFile;

extern const SkiesEmbeddedFile skies_bundled_mod_files[];

/* The `version:` value of a mod.txt's text, or "" when it has none. */
static void version_of(const char *text, size_t size, char *out, size_t out_size) {
    size_t start = 0;
    out[0] = 0;
    while (start < size) {
        char line[256], value[64];
        size_t end = start, length;
        while (end < size && text[end] != '\n') {
            end++;
        }
        length = end - start < sizeof(line) - 1 ? end - start : sizeof(line) - 1;
        memcpy(line, text + start, length);
        line[length] = 0;
        if (sscanf(line, " version : %63s", value) == 1) {
            snprintf(out, out_size, "%s", value);
            return;
        }
        start = end + 1;
    }
}

static void installed_version(const char *folder, char *out, size_t out_size) {
    char path[1200], text[4096];
    size_t size;
    FILE *file;
    snprintf(path, sizeof(path), "%s/mod.txt", folder);
    out[0] = 0;
    file = fopen(path, "rb");
    if (file == NULL) {
        return;
    }
    size = fread(text, 1, sizeof(text), file);
    fclose(file);
    version_of(text, size, out, out_size);
}

/* The length of `path`'s first component (the mod's name). */
static size_t mod_name_length(const char *path) {
    const char *slash = strchr(path, '/');
    return slash != NULL ? (size_t)(slash - path) : 0;
}

static int write_file(const char *folder, const char *relative, const unsigned char *data, unsigned long size) {
    char path[1400], parent[1400];
    char *slash;
    FILE *file;
    int ok;
    snprintf(path, sizeof(path), "%s/%s", folder, relative);
    snprintf(parent, sizeof(parent), "%s", path);
    slash = strrchr(parent, '/');
    if (slash != NULL) {
        *slash = 0;
        if (!skies_script_make_folders(parent)) {
            return 0;
        }
    }
    file = fopen(path, "wb");
    if (file == NULL) {
        return 0;
    }
    ok = fwrite(data, 1, size, file) == size;
    return fclose(file) == 0 && ok;
}

/* Writes the files of the mod starting at `first` (its name `length` bytes long) into
 * <mods>/<name>, moving an installed copy of another version aside. */
static void install_mod(const char *mods, const SkiesEmbeddedFile *first, size_t length) {
    char name[64], folder[1200], temp[1300], aside[1400], bundled[64], installed[64];
    unsigned long tag = (unsigned long)time(NULL) ^ ((unsigned long)(uintptr_t)&tag >> 4);
    const SkiesEmbeddedFile *file;
    int has_folder, ok = 1;

    snprintf(name, sizeof(name), "%.*s", (int)length, first->path);
    snprintf(folder, sizeof(folder), "%s/%s", mods, name);
    bundled[0] = 0;
    for (file = first; file->path != NULL && strncmp(file->path, first->path, length + 1) == 0; file++) {
        if (strcmp(file->path + length + 1, "mod.txt") == 0) {
            version_of((const char *)file->data, file->size, bundled, sizeof(bundled));
        }
    }
    has_folder = skies_script_is_folder(folder);
    installed_version(folder, installed, sizeof(installed));
    if (has_folder && strcmp(installed, bundled) == 0) {
        return;
    }

    snprintf(temp, sizeof(temp), "%s/.bundled-%s-%lx", mods, name, tag);
    skies_script_remove_tree(temp);
    for (file = first; ok && file->path != NULL && strncmp(file->path, first->path, length + 1) == 0; file++) {
        ok = write_file(temp, file->path + length + 1, file->data, file->size);
    }
    if (!ok) {
        skies_log(SKIES_LOG_WARNING, MODULE, "the bundled mod %s could not be written into %s", name, mods);
        skies_script_remove_tree(temp);
        return;
    }
    if (has_folder) {
        snprintf(aside, sizeof(aside), "%s/_%s-%s", mods, name, installed[0] != 0 ? installed : "old");
        if (skies_script_is_folder(aside)) {
            snprintf(aside, sizeof(aside), "%s/_%s-%s-%lx", mods, name, installed[0] != 0 ? installed : "old", tag);
        }
        if (!skies_script_rename(folder, aside)) {
            skies_script_remove_tree(temp); /* another copy of the game got there first */
            return;
        }
        skies_log(SKIES_LOG_INFO, MODULE, "moved %s (version %s) aside to %s for the game's version %s", folder,
                  installed[0] != 0 ? installed : "unknown", aside, bundled);
    }
    if (skies_script_rename(temp, folder)) {
        skies_log(SKIES_LOG_INFO, MODULE, "added the bundled mod %s (off until you turn it on) to %s", name, mods);
    }
    skies_script_remove_tree(temp);
}

void skies_bundled_mods_install(const char *scripts_folder) {
    char mods[1100];
    const SkiesEmbeddedFile *file = skies_bundled_mod_files;
    if (scripts_folder == NULL || file->path == NULL) {
        return;
    }
    snprintf(mods, sizeof(mods), "%s/mods", scripts_folder);
    if (!skies_script_make_folders(mods)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s could not be made: the bundled mods are not added", mods);
        return;
    }
    while (file->path != NULL) {
        size_t length = mod_name_length(file->path);
        const SkiesEmbeddedFile *next = file;
        if (length == 0 || length >= 64) {
            file++; /* a file directly under assets/mods (a README) is not a mod */
            continue;
        }
        install_mod(mods, file, length);
        while (next->path != NULL && strncmp(next->path, file->path, length + 1) == 0) {
            next++;
        }
        file = next;
    }
}
