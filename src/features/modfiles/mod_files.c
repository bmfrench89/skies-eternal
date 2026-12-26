/*
 * Disc files from mods (docs/modding/files.md, decision 0029).
 *
 * A mod can put whole files in place of the disc's: a model file written by
 * tools/models/models.py import, a texture archive, any file the game opens by path.
 * The files come from each mod's files/ folder in the scripts folder's mods/ (in load
 * order, as the enemy scripts' mods load: skies_script_mods) and then from --files <dir>,
 * each laid out as the disc is (files/field/a002a.mld replaces /field/a002a.mld). A later
 * folder wins. Aurora's DVD layer serves them (aurora_dvd_overlay_files): a replaced file
 * keeps its entry number, so the drive model (src/sdk/dvd.c) still times its reads at the
 * disc file's place, with the new file's length; a path the disc does not have becomes a
 * new file the game can open by name.
 *
 * Registered after the scripts are converted from the disc (skies_scripts_load), so every
 * converter reads the disc's own files. Game thread, once; aurora's DVD worker then calls
 * the callbacks below, each open on a handle of its own.
 *
 * A language other than English (decision 0046, src/features/language) lends files from the
 * European disc the same way, and the Japanese voices theirs from the Japanese disc. They go
 * in first, so a mod's file of the same path, and then
 * --files, still win. Aurora takes one set of callbacks, so each file carries its own
 * (SkiesOverlaySource): a host file's open a FILE, a lent file's open the other disc's file.
 *
 * A copy of one of the player's own disc files under a new name (fork): a mod's text file
 * `<path>.from` that names a disc file ("field/a101b.mld") puts that file at <path>
 * (/field/a360a.mld), lent from the disc the game runs from, as the languages lend theirs. So
 * a mod can add maps and scripts built on the disc's without carrying any of the disc's bytes
 * (Sky Sanctum's rooms, docs/modding/files.md "Copies of disc files"). A `<path>.patch` beside
 * the `.from` changes the copy (mod_patch.h): the copy is then built once, at start-up, from
 * the disc file's unpacked bytes, and served from memory (docs/modding/files.md, "A copy with
 * a patch").
 *
 * A mod's battle effect scripts (fork, mod_effects.h): effects/<folder>/<name>.lua patches or
 * replaces the disc's effect file of that name; the file is built once, at start-up, from the
 * disc's and the mods' scripts, and served from memory as a patched copy is.
 *
 * A folder's aliases.txt gives a file the disc does not have another file's contents, one
 * "new existing" pair a line: how soa-editor's new scenes borrow a map
 * (docs/modding/soa-editor.md).
 */

#include "platform.h"
#include "scripting.h"
#include "mod_places.h"
#include "mod_patch.h"
#include "mod_effects.h"
#include "../effects/effect_lua.h"
#include "../../game/include/battle_access.h"
#include "../language/disc_source.h"
#include "../language/language.h"
#include "../language/voices.h"
#include "../restorations/smoking_pose.h"

#include <stddef.h>
#include <stdint.h> /* before aurora/dvd.h, whose callbacks use int64_t */

#include <dolphin/dvd.h>

#include <aurora/dvd.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::files"

static char files_dir[1024];
static const char files_label[] = "--files";

void skies_mod_files_configure(const char *dir) { snprintf(files_dir, sizeof(files_dir), "%s", dir); }

/* What aurora's userData points to: the file's callbacks and what they open. */
typedef struct Source {
    const SkiesOverlaySource *ops;
    void *source;
} Source;

typedef struct Replacement {
    char disc_path[512]; /* "/field/a002a.mld" */
    Source *source;
    size_t size;
    const char *mod; /* the mod's name, "--files" or the language */
} Replacement;

typedef struct Gathering {
    Replacement *items;
    int count, capacity;
    const char *mod;
    const char *mod_folder; /* <scripts>/mods/<mod> while a mod's files are gathered, else NULL */
    int mod_off;            /* that mod's field scripts do not play (skies_field_mod_scripts_play) */
    int errors;
    char (*aliases)[2][256]; /* aliases.txt: the new path, then the file it is a copy of */
    const char **alias_mods;
    int alias_count;
} Gathering;

static int same_path(const char *a, const char *b) {
    for (; *a != 0 && *b != 0; a++, b++) {
        char x = *a >= 'a' && *a <= 'z' ? (char)(*a - 'a' + 'A') : *a;
        char y = *b >= 'a' && *b <= 'z' ? (char)(*b - 'a' + 'A') : *b;
        if (x != y) {
            return 0;
        }
    }
    return *a == *b;
}

/* The first `n` characters of each alike, case aside. */
static int same_chars(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        char x = a[i] >= 'a' && a[i] <= 'z' ? (char)(a[i] - 'a' + 'A') : a[i];
        char y = b[i] >= 'a' && b[i] <= 'z' ? (char)(b[i] - 'a' + 'A') : b[i];
        if (x != y || x == 0) {
            return 0;
        }
    }
    return 1;
}

/* Any part of the path starting with '.' (.DS_Store, a folder an editor keeps). */
static int hidden(const char *relative) {
    const char *part = relative;
    while (part != NULL) {
        if (part[0] == '.') {
            return 1;
        }
        part = strchr(part, '/');
        part = part != NULL ? part + 1 : NULL;
    }
    return 0;
}

/* A host file's callbacks: a handle is a FILE. */
static void *host_open(void *path) { return fopen((const char *)path, "rb"); }

static void host_close(void *handle) { fclose((FILE *)handle); }

static int64_t host_read(void *handle, uint8_t *buffer, size_t length) {
    size_t read = fread(buffer, 1, length, (FILE *)handle);
    return read == 0 && ferror((FILE *)handle) ? -1 : (int64_t)read;
}

static int64_t host_seek(void *handle, int64_t offset, int32_t whence) {
    FILE *file = handle;
    if (fseek(file, (long)offset, whence) != 0) {
        return -1;
    }
    return (int64_t)ftell(file);
}

static const SkiesOverlaySource host_file = {host_open, host_close, host_read, host_seek};

/* A patched copy's bytes, kept for the run; a handle reads them from where it stands. */
typedef struct Blob {
    unsigned char *data;
    size_t length;
} Blob;

typedef struct BlobCursor {
    const Blob *blob;
    size_t at;
} BlobCursor;

static void *blob_open(void *source) {
    BlobCursor *cursor = malloc(sizeof(*cursor));
    if (cursor != NULL) {
        cursor->blob = source;
        cursor->at = 0;
    }
    return cursor;
}

static void blob_close(void *handle) { free(handle); }

static int64_t blob_read(void *handle, uint8_t *buffer, size_t length) {
    BlobCursor *cursor = handle;
    size_t left = cursor->at < cursor->blob->length ? cursor->blob->length - cursor->at : 0;
    if (length > left) {
        length = left;
    }
    memcpy(buffer, cursor->blob->data + cursor->at, length);
    cursor->at += length;
    return (int64_t)length;
}

static int64_t blob_seek(void *handle, int64_t offset, int32_t whence) {
    BlobCursor *cursor = handle;
    int64_t base = whence == SEEK_SET ? 0 : whence == SEEK_CUR ? (int64_t)cursor->at : (int64_t)cursor->blob->length;
    if (base + offset < 0) {
        return -1;
    }
    cursor->at = (size_t)(base + offset);
    return base + offset;
}

static const SkiesOverlaySource blob_file = {blob_open, blob_close, blob_read, blob_seek};

static void free_source(Source *source) {
    if (source != NULL && source->ops == &host_file) {
        free(source->source);
    }
    if (source != NULL && source->ops == &blob_file) {
        free(((Blob *)source->source)->data);
        free(source->source);
    }
    free(source);
}

/* Puts `disc_path` in the set: in place of an earlier entry of the same path, or new. */
static void add(Gathering *gathering, const char *disc_path, size_t size, const SkiesOverlaySource *ops,
                void *what) {
    Replacement *item = NULL;
    Source *source = malloc(sizeof(*source));
    int i;

    if (source == NULL) {
        gathering->errors++;
        return;
    }
    source->ops = ops;
    source->source = what;
    for (i = 0; i < gathering->count; i++) {
        if (same_path(gathering->items[i].disc_path, disc_path)) {
            item = &gathering->items[i];
            skies_log(SKIES_LOG_INFO, MODULE, "%s: %s replaces %s's", gathering->mod, disc_path + 1, item->mod);
            free_source(item->source);
            break;
        }
    }
    if (item == NULL) {
        if (gathering->count == gathering->capacity) {
            int capacity = gathering->capacity != 0 ? gathering->capacity * 2 : 64;
            Replacement *grown = realloc(gathering->items, (size_t)capacity * sizeof(*grown));
            if (grown == NULL) {
                free_source(source);
                gathering->errors++;
                return;
            }
            gathering->items = grown;
            gathering->capacity = capacity;
        }
        item = &gathering->items[gathering->count++];
    }
    snprintf(item->disc_path, sizeof(item->disc_path), "%s", disc_path);
    item->source = source;
    item->size = size;
    item->mod = gathering->mod;
}

/* A file the port lends: the chosen language's, the voices', the victory pose's. */
static void gather_lent(void *context, const char *disc_path, size_t size, const SkiesOverlaySource *ops,
                        void *source) {
    add(context, disc_path, size, ops, source);
}

#define FROM_SUFFIX ".from"
#define PATCH_SUFFIX ".patch"

/* The disc the game runs from, opened on its own for the copies (kept for the run: the lent
 * files' sources point into it). NULL when it cannot be opened. */
static SkiesDisc *primary_disc(void) {
    static SkiesDisc *disc;
    static int tried;
    if (!tried) {
        tried = 1;
        disc = skies_disc_open(skies_language_primary_path());
    }
    return disc;
}

/* The copy changed by its patch, when there is one: `<copy>.patch` beside its `.from` (`path`,
 * `relative`), or the patch the `.from`'s second line names (`named`, a path under the mod's
 * files folder, so copies of one disc file can share a patch). Puts the patched bytes in the
 * set and returns 1. Returns 0 when there is no patch, or when the patch cannot be used
 * (reported; the plain copy then stands). */
static int gather_patched(Gathering *gathering, SkiesDisc *disc, const char *path, const char *relative,
                          const char *named, const char *disc_file, const char *disc_path) {
    char patch_path[1400], patch_name[512];
    size_t n = strlen(path) - (sizeof(FROM_SUFFIX) - 1);
    size_t root = strlen(path) - strlen(relative); /* the files folder, with its separator */
    unsigned char *patch = NULL, *packed = NULL, *unpacked = NULL, *result;
    size_t patch_length = 0, packed_length = 0, unpacked_length = 0, result_length = 0;
    const char *why = "cannot read it";
    FILE *file;
    long size;
    Blob *blob;

    if (named != NULL) {
        size_t named_length = strlen(named);
        if (named_length <= sizeof(PATCH_SUFFIX) - 1 ||
            !same_path(named + named_length - (sizeof(PATCH_SUFFIX) - 1), PATCH_SUFFIX) || strstr(named, "..") ||
            named[0] == '/' || named[0] == '\\' || strchr(named, ':') || root + named_length + 1 > sizeof(patch_path)) {
            skies_log(SKIES_LOG_WARNING, MODULE,
                      "%s: %s: its second line, %s, is not a .patch in the mod's files folder; the copy stands unchanged",
                      gathering->mod, relative, named);
            return 0;
        }
        memcpy(patch_path, path, root);
        memcpy(patch_path + root, named, named_length + 1);
        snprintf(patch_name, sizeof(patch_name), "%s", named);
        file = fopen(patch_path, "rb");
        if (file == NULL) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s: %s: no patch %s; the copy stands unchanged", gathering->mod,
                      relative, named);
            return 0;
        }
    } else {
        if (n + sizeof(PATCH_SUFFIX) > sizeof(patch_path)) {
            return 0;
        }
        memcpy(patch_path, path, n);
        memcpy(patch_path + n, PATCH_SUFFIX, sizeof(PATCH_SUFFIX));
        snprintf(patch_name, sizeof(patch_name), "%.*s%s", (int)(strlen(relative) - (sizeof(FROM_SUFFIX) - 1)),
                 relative, PATCH_SUFFIX);
        file = fopen(patch_path, "rb");
    }
    if (file == NULL) {
        return 0;
    }
    if (fseek(file, 0, SEEK_END) == 0 && (size = ftell(file)) > 0 && fseek(file, 0, SEEK_SET) == 0 &&
        (patch = malloc((size_t)size)) != NULL && fread(patch, 1, (size_t)size, file) == (size_t)size) {
        patch_length = (size_t)size;
    }
    fclose(file);
    if (patch_length != 0) {
        packed = skies_disc_read(disc, disc_file, &packed_length);
        why = "the disc has no such file";
    }
    if (packed != NULL) {
        /* The patch is made on the unpacked bytes, as the game reads them. */
        unpacked = skies_aklz_unpack(packed, packed_length, &unpacked_length);
        result = unpacked != NULL ? skies_mod_patch_apply(unpacked, unpacked_length, patch, patch_length, &result_length, &why)
                                  : skies_mod_patch_apply(packed, packed_length, patch, patch_length, &result_length, &why);
        blob = result != NULL ? malloc(sizeof(*blob)) : NULL;
        if (blob != NULL) {
            blob->data = result;
            blob->length = result_length;
            add(gathering, disc_path, result_length, &blob_file, blob);
            skies_log(SKIES_LOG_INFO, MODULE, "%s: %s is a copy of the disc's %s, changed by %s (%zu bytes)",
                      gathering->mod, disc_path + 1, disc_file, patch_name, result_length);
            free(patch);
            free(packed);
            free(unpacked);
            return 1;
        }
        if (result != NULL) {
            free(result);
            why = "out of memory";
        }
    }
    skies_log(SKIES_LOG_WARNING, MODULE, "%s: %s: %s; the copy stands unchanged", gathering->mod, patch_name, why);
    free(patch);
    free(packed);
    free(unpacked);
    return 0;
}

/* A battle effect file the mods' scripts changed (skies_mod_effects_build), for the set. */
typedef struct EffectsGathering {
    Gathering *gathering;
    char (*labels)[80];
} EffectsGathering;

static void gather_effects(void *context, int mod, const char *disc_path, uint8_t *data, size_t length) {
    EffectsGathering *effects = context;
    Blob *blob = malloc(sizeof(*blob));
    if (blob == NULL) {
        free(data);
        effects->gathering->errors++;
        return;
    }
    blob->data = data;
    blob->length = length;
    effects->gathering->mod = effects->labels[mod];
    add(effects->gathering, disc_path, length, &blob_file, blob);
    skies_log(SKIES_LOG_INFO, MODULE, "%s: %s built with the mods' effect scripts (%zu bytes)",
              effects->gathering->mod, disc_path + 1, length);
}

/* `relative`'s path without ".from" names the copy; the file's first line the disc file. */
static void gather_copy(Gathering *gathering, const char *path, const char *relative) {
    char disc_path[512], from[512];
    size_t length = strlen(relative) - (sizeof(FROM_SUFFIX) - 1);
    FILE *file = fopen(path, "rb");
    size_t n;
    char *start, *end, *named = NULL, *named_end, *next;
    SkiesDisc *disc;

    n = file != NULL ? fread(from, 1, sizeof(from) - 1, file) : 0;
    if (file != NULL) {
        fclose(file);
    }
    from[n] = 0;
    for (start = from; *start == ' ' || *start == '\t' || *start == '/'; start++) {
    }
    for (end = start; *end != 0 && *end != '\r' && *end != '\n'; end++) {
    }
    /* A second line, when there is one, names the copy's patch (gather_patched). */
    for (next = end; *next == '\r' || *next == '\n' || *next == ' ' || *next == '\t'; next++) {
    }
    if (*next != 0) {
        named = next;
        for (named_end = named; *named_end != 0 && *named_end != '\r' && *named_end != '\n'; named_end++) {
        }
        while (named_end > named && (named_end[-1] == ' ' || named_end[-1] == '\t')) {
            named_end--;
        }
        *named_end = 0;
    }
    while (end > start && (end[-1] == ' ' || end[-1] == '\t')) {
        end--;
    }
    *end = 0;
    if (length + 2 > sizeof(disc_path) || *start == 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s: names no disc file; skipped", gathering->mod, relative);
        gathering->errors++;
        return;
    }
    disc_path[0] = '/';
    memcpy(disc_path + 1, relative, length);
    disc_path[length + 1] = 0;
    disc = primary_disc();
    if (disc != NULL && gather_patched(gathering, disc, path, relative, named, start, disc_path)) {
        return;
    }
    if (disc == NULL || !skies_disc_lend(disc, start, disc_path, gather_lent, gathering)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s: %s; skipped", gathering->mod, relative,
                  disc == NULL ? "the disc could not be opened for it" : "the disc has no such file");
        gathering->errors++;
        return;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "%s: %s is a copy of the disc's %s", gathering->mod, disc_path + 1, start);
}

/* Whether `relative` (field/<name>.sct, or its .from) is the file a mod brings for its own
 * events/<name>.lua to play over: a room of its own stands on one (Sky Sanctum's
 * field/me360a.sct.from). */
static int stands_for_script(const Gathering *gathering, const char *relative) {
    static const char field[] = "field/";
    char name[64], path[1400];
    size_t length = strlen(relative), n;
    FILE *file;

    if (length > sizeof(FROM_SUFFIX) - 1 &&
        same_path(relative + length - (sizeof(FROM_SUFFIX) - 1), FROM_SUFFIX)) {
        length -= sizeof(FROM_SUFFIX) - 1;
    }
    if (length <= sizeof(field) - 1 + 4 || !same_chars(relative, field, sizeof(field) - 1) ||
        !same_chars(relative + length - 4, ".sct", 4)) {
        return 0;
    }
    n = length - (sizeof(field) - 1) - 4;
    if (n >= sizeof(name) || memchr(relative + sizeof(field) - 1, '/', n) != NULL) {
        return 0;
    }
    for (size_t i = 0; i < n; i++) {
        char c = relative[sizeof(field) - 1 + i];
        name[i] = c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c; /* as the field hook names it */
    }
    name[n] = 0;
    snprintf(path, sizeof(path), "%s/events/%s.lua", gathering->mod_folder, name);
    file = fopen(path, "rb");
    if (file != NULL) {
        fclose(file);
    }
    return file != NULL;
}

/* A disc file read whole, for an alias of it: a handle is where the reading is. */
typedef struct DiscCopy {
    unsigned char *data;
    size_t size;
} DiscCopy;

typedef struct DiscCopyHandle {
    const DiscCopy *copy;
    size_t at;
} DiscCopyHandle;

static void *copy_open(void *source) {
    DiscCopyHandle *handle = calloc(1, sizeof(*handle));
    if (handle != NULL) {
        handle->copy = source;
    }
    return handle;
}

static void copy_close(void *handle) { free(handle); }

static int64_t copy_read(void *opened, uint8_t *buffer, size_t length) {
    DiscCopyHandle *handle = opened;
    size_t left = handle->copy->size - handle->at;
    if (length > left) {
        length = left;
    }
    memcpy(buffer, handle->copy->data + handle->at, length);
    handle->at += length;
    return (int64_t)length;
}

static int64_t copy_seek(void *opened, int64_t offset, int32_t whence) {
    DiscCopyHandle *handle = opened;
    int64_t at = offset + (whence == SEEK_SET ? 0 : (int64_t)(whence == SEEK_CUR ? handle->at : handle->copy->size));
    if (at < 0 || (uint64_t)at > handle->copy->size) {
        return -1;
    }
    handle->at = (size_t)at;
    return at;
}

static const SkiesOverlaySource disc_copy = {copy_open, copy_close, copy_read, copy_seek};

/* Reads a folder's aliases.txt. The pairs are put on the disc after every folder is gathered
 * (add_aliases), so an alias of a file a mod replaces is a copy of the mod's. */
static void read_aliases(Gathering *gathering, const char *path) {
    FILE *file = fopen(path, "r");
    char line[600];
    int number = 0;

    if (file == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: aliases.txt: cannot read it; skipped", gathering->mod);
        gathering->errors++;
        return;
    }
    while (fgets(line, sizeof(line), file) != NULL) {
        char pair[2][254], extra[2];
        const char *text = line + strspn(line, " \t\r\n");
        void *grown;
        int i;

        number++;
        if (*text == 0 || *text == '#') {
            continue;
        }
        if (sscanf(text, "%253s %253s %1s", pair[0], pair[1], extra) != 2) {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s: aliases.txt:%d: not \"new existing\"; skipped", gathering->mod,
                      number);
            gathering->errors++;
            continue;
        }
        /* As a file of its own would be (gather). */
        if (gathering->mod_folder != NULL && gathering->mod_off &&
            stands_for_script(gathering, pair[0] + (pair[0][0] == '/'))) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s: %s left off: the mod's field scripts do not play this run",
                      gathering->mod, pair[0]);
            continue;
        }
        grown = realloc(gathering->aliases, (size_t)(gathering->alias_count + 1) * sizeof(*gathering->aliases));
        if (grown != NULL) {
            gathering->aliases = grown;
            grown = realloc(gathering->alias_mods,
                            (size_t)(gathering->alias_count + 1) * sizeof(*gathering->alias_mods));
        }
        if (grown == NULL) {
            gathering->errors++;
            break;
        }
        gathering->alias_mods = grown;
        gathering->alias_mods[gathering->alias_count] = gathering->mod;
        for (i = 0; i < 2; i++) {
            snprintf(gathering->aliases[gathering->alias_count][i], sizeof(gathering->aliases[0][0]), "/%s",
                     pair[i] + (pair[i][0] == '/'));
        }
        gathering->alias_count++;
    }
    fclose(file);
}

/* Puts each alias in the set, unless a folder has a file of that name. An error in a mod's
 * counts in mod_errors too: it is skipped, where one under --files stops the game. */
static void add_aliases(Gathering *gathering, int *mod_errors) {
    int i, j;

    for (i = 0; i < gathering->alias_count; i++) {
        const char *name = gathering->aliases[i][0];
        const char *existing = gathering->aliases[i][1];
        const Replacement *item = NULL;

        gathering->mod = gathering->alias_mods[i];
        for (j = 0; j < gathering->count && !same_path(gathering->items[j].disc_path, name); j++) {
        }
        if (j < gathering->count) {
            skies_log(SKIES_LOG_INFO, MODULE, "%s: aliases.txt: %s is a file of %s's; the alias is left out",
                      gathering->mod, name + 1, gathering->items[j].mod);
            continue;
        }
        for (j = 0; j < gathering->count && item == NULL; j++) {
            item = same_path(gathering->items[j].disc_path, existing) ? &gathering->items[j] : NULL;
        }
        if (item != NULL) {
            const SkiesOverlaySource *ops = item->source->ops;
            void *what = item->source->source;
            size_t size = item->size;
            if (ops == &host_file) {
                char *path = malloc(strlen(what) + 1);
                if (path == NULL) {
                    gathering->errors++;
                    *mod_errors += gathering->mod != files_label;
                    continue;
                }
                memcpy(path, what, strlen(what) + 1);
                what = path;
            }
            add(gathering, name, size, ops, what);
        } else {
            DiscCopy *copy = malloc(sizeof(*copy));
            s32 entry = DVDConvertPathToEntrynum(existing);
            if (copy == NULL || entry < 0 || (copy->data = skies_disc_read_whole(entry, &copy->size)) == NULL) {
                skies_log(SKIES_LOG_ERROR, MODULE, "%s: aliases.txt: %s: the disc has no %s; skipped", gathering->mod,
                          name + 1, existing + 1);
                gathering->errors++;
                *mod_errors += gathering->mod != files_label;
                free(copy);
                continue;
            }
            add(gathering, name, copy->size, &disc_copy, copy);
        }
        skies_log(SKIES_LOG_INFO, MODULE, "%s: %s is a copy of %s", gathering->mod, name + 1, existing + 1);
    }
    free(gathering->aliases);
    free(gathering->alias_mods);
    gathering->aliases = NULL;
    gathering->alias_mods = NULL;
    gathering->alias_count = 0;
}

static void gather(void *context, const char *path, const char *relative) {
    Gathering *gathering = context;
    char disc_path[512];
    char *host_path;
    FILE *file;
    long size;
    size_t relative_length = strlen(relative);

    if (hidden(relative)) {
        return;
    }
    if (same_path(relative, "aliases.txt")) {
        read_aliases(gathering, path);
        return;
    }
    /* A mod whose field scripts do not play this run (a European language, a room of its own
     * that does not compile: field_hook.c, check_mods) leaves off what stands for them, so
     * its rooms do not exist and a save in one loads on the world map (missing_room.c). */
    if (gathering->mod_folder != NULL && gathering->mod_off && stands_for_script(gathering, relative)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s: %s left off: the mod's field scripts do not play this run",
                  gathering->mod, relative);
        return;
    }
    if (relative_length > sizeof(FROM_SUFFIX) - 1 &&
        same_path(relative + relative_length - (sizeof(FROM_SUFFIX) - 1), FROM_SUFFIX)) {
        gather_copy(gathering, path, relative);
        return;
    }
    /* A copy's patch: read with its `.from` (gather_patched), never a disc file of its own. */
    if (relative_length > sizeof(PATCH_SUFFIX) - 1 &&
        same_path(relative + relative_length - (sizeof(PATCH_SUFFIX) - 1), PATCH_SUFFIX)) {
        return;
    }
    if (snprintf(disc_path, sizeof(disc_path), "/%s", relative) >= (int)sizeof(disc_path)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s: path too long; skipped", gathering->mod, relative);
        gathering->errors++;
        return;
    }
    file = fopen(path, "rb");
    if (file == NULL || fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) < 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s: cannot read it; skipped", gathering->mod, relative);
        if (file != NULL) {
            fclose(file);
        }
        gathering->errors++;
        return;
    }
    fclose(file);
    if ((unsigned long)size > 0x7FFFFFFFul) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s: larger than the game can read; skipped", gathering->mod,
                  relative);
        gathering->errors++;
        return;
    }
    host_path = malloc(strlen(path) + 1);
    if (host_path == NULL) {
        gathering->errors++;
        return;
    }
    memcpy(host_path, path, strlen(path) + 1);
    add(gathering, disc_path, (size_t)size, &host_file, host_path);
}

/* Aurora's callbacks: each file's own, behind a handle that remembers them. */
typedef struct Handle {
    const SkiesOverlaySource *ops;
    void *inner;
} Handle;

static void *overlay_open(void *userdata) {
    const Source *source = userdata;
    Handle *handle = malloc(sizeof(*handle));
    if (handle == NULL) {
        return NULL;
    }
    handle->ops = source->ops;
    handle->inner = source->ops->open(source->source);
    if (handle->inner == NULL) {
        free(handle);
        return NULL;
    }
    return handle;
}

static void overlay_close(void *opened) {
    Handle *handle = opened;
    handle->ops->close(handle->inner);
    free(handle);
}

static int64_t overlay_read(void *opened, uint8_t *buffer, size_t length) {
    Handle *handle = opened;
    return handle->ops->read(handle->inner, buffer, length);
}

static int64_t overlay_seek(void *opened, int64_t offset, int32_t whence) {
    Handle *handle = opened;
    return handle->ops->seek(handle->inner, offset, whence);
}

int skies_mod_files_load(void) {
    static char mods[SKIES_SCRIPT_MODS_MAX][64];
    static char mod_labels[SKIES_SCRIPT_MODS_MAX][80];
    Gathering gathering = {0};
    AuroraOverlayCallbacks callbacks = {overlay_open, overlay_close, overlay_read, overlay_seek};
    AuroraOverlayFile *files;
    s32 *entries;
    const char *scripts = skies_scripts_folder();
    char path[1300];
    static char language_label[48];
    static char voices_label[48];
    static const char pose_label[] = "victory pose";
    int count = 0, replaced = 0, added = 0, lent = 0, mod_errors, i;
    s32 base = aurora_dvd_base_entry_count();

    /* The chosen language's files first, then the voices', so mods and --files win over them. */
    snprintf(language_label, sizeof(language_label), "language %s", skies_language_code());
    gathering.mod = language_label;
    skies_language_files(gather_lent, &gathering);
    snprintf(voices_label, sizeof(voices_label), "voices %s", skies_voices_code());
    gathering.mod = voices_label;
    skies_voices_files(gather_lent, &gathering);

    /* The names the mods give the routes they add (mod_places.h): the second screen and the
     * save list show them. */
    skies_mod_places_load(scripts);
    if (scripts != NULL) {
        count = skies_script_mods(scripts, mods, SKIES_SCRIPT_MODS_MAX);
        for (i = 0; i < count; i++) {
            char mod_folder[1200];
            snprintf(mod_folder, sizeof(mod_folder), "%s/mods/%s", scripts, mods[i]);
            snprintf(path, sizeof(path), "%s/files", mod_folder);
            snprintf(mod_labels[i], sizeof(mod_labels[i]), "mod %s", mods[i]);
            gathering.mod = mod_labels[i];
            gathering.mod_folder = mod_folder;
            gathering.mod_off = !skies_field_mod_scripts_play(mods[i]);
            skies_script_list_files(path, "", gather, &gathering);
        }
        gathering.mod_folder = NULL;
        if (count > 0) {
            EffectsGathering effects = {&gathering, mod_labels};
            skies_effect_lua_set_slot_lookup(battle_action_routine);
            gathering.errors +=
                skies_mod_effects_build(scripts, mods, count, primary_disc, gather_effects, &effects);
        }
    }
    mod_errors = gathering.errors;
    if (files_dir[0] != 0) {
        gathering.mod = files_label;
        if (!skies_script_list_files(files_dir, "", gather, &gathering)) {
            skies_log(SKIES_LOG_ERROR, MODULE, "--files %s is not a folder", files_dir);
            free(gathering.items);
            return 0;
        }
    }
    add_aliases(&gathering, &mod_errors);
    /* Gilder's smoking victory pose, unless something above has a version of what it is made
     * from. */
    for (i = 0; i < gathering.count && !skies_smoking_pose_uses(gathering.items[i].disc_path); i++) {
    }
    gathering.mod = pose_label;
    skies_smoking_pose_files(i < gathering.count, gather_lent, &gathering);
    /* A file under --files that cannot be used stops the game; one in a mod is skipped. */
    if (gathering.count == 0) {
        free(gathering.items);
        return gathering.errors == mod_errors;
    }

    files = calloc((size_t)gathering.count, sizeof(*files));
    entries = calloc((size_t)gathering.count, sizeof(*entries));
    if (files == NULL || entries == NULL) {
        free(files);
        free(entries);
        free(gathering.items);
        return 0;
    }
    for (i = 0; i < gathering.count; i++) {
        files[i].fileName = gathering.items[i].disc_path;
        files[i].userData = gathering.items[i].source;
        files[i].size = gathering.items[i].size;
    }
    aurora_dvd_overlay_callbacks(&callbacks);
    aurora_dvd_overlay_files(files, (size_t)gathering.count, entries);
    for (i = 0; i < gathering.count; i++) {
        const Replacement *item = &gathering.items[i];
        if (entries[i] < 0) {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s could not be put on the disc", item->mod, item->disc_path + 1);
            gathering.errors++;
            mod_errors += item->mod != files_label;
        } else if (item->mod == language_label || item->mod == voices_label ||
                   item->mod == pose_label) {
            lent++; /* each says how many */
        } else if (entries[i] < base) {
            skies_log(SKIES_LOG_INFO, MODULE, "%s: %s in place of the disc's", item->mod, item->disc_path + 1);
            replaced++;
        } else {
            skies_log(SKIES_LOG_INFO, MODULE, "%s: %s added (the disc has no such file)", item->mod,
                      item->disc_path + 1);
            added++;
        }
    }
    skies_log(SKIES_LOG_INFO, MODULE, "%d disc files replaced and %d added by mods; %d lent by the port", replaced,
              added, lent);
    /* Aurora copies the paths; the sources stay with it (userData) for the rest of the run. */
    free(files);
    free(entries);
    free(gathering.items);
    return gathering.errors == mod_errors;
}
