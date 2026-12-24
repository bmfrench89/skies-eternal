/*
 * Importing a second disc once (disc_import.h).
 *
 * The file written is a GameCube disc image: the original's header and region information
 * (with the import's mark in the header's unused bytes), its main.dol, a file table of the
 * kept files at their own paths, and the files.
 */

#include "disc_import.h"

#include "disc_source.h"
#include "language.h"
#include "platform.h"
#include "voices.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::disc"

/* The mark, in the disc header's unused bytes, and the version after it. */
#define MARK_AT 0x200
#define MARK "Skies Eternal import"
#define MARK_SIZE 0x18
#define MARK_END (MARK_AT + MARK_SIZE + 4)

#define DOL_AT 0x2500  /* past the header, the region information and an empty apploader */
#define FILE_ALIGN 32  /* what the disc drive reads by */
#define SECTOR 0x8000u /* what nod reads by: the image ends on one */

typedef struct Kept {
    char *path; /* "/field/a002a.sct" */
    uint32_t size;
    uint32_t at;
    SkiesOverlaySource ops;
    void *source;
} Kept;

typedef struct Import {
    Kept *files;
    size_t count, room;
    int failed;
    uint8_t *table;
    uint32_t table_size;
    uint8_t *dol;
    size_t dol_size;
    uint64_t total, done; /* bytes to write and compare, and those behind it */
    SkiesDiscImportProgress progress;
    void *context;
    SkiesDiscImportResult *result;
} Import;

static void put32(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static uint32_t aligned(uint32_t at, uint32_t by) { return (at + by - 1) / by * by; }

const char *skies_disc_import_name(const char *id) {
    return strcmp(id, SKIES_DISC_JP) == 0 ? "japanese" SKIES_DISC_IMPORT_EXTENSION
                                          : "european" SKIES_DISC_IMPORT_EXTENSION;
}

int skies_disc_import_version(const char *path) {
    uint8_t head[MARK_END];
    int version = 0;
    SDL_IOStream *io = path != NULL && path[0] != 0 ? SDL_IOFromFile(path, "rb") : NULL;
    if (io == NULL) {
        return 0;
    }
    if (SDL_ReadIO(io, head, sizeof(head)) == sizeof(head) && memcmp(head + MARK_AT, MARK, sizeof(MARK)) == 0) {
        version = (int)get32(head + MARK_AT + MARK_SIZE);
    }
    SDL_CloseIO(io);
    return version;
}

/* --------------------------------------------------------------------------- */
/* What is kept */

static int wanted_eu(const char *path) { return skies_language_borrows(SKIES_DISC_EU, path); }

static int wanted_jp(const char *path) {
    return skies_language_borrows(SKIES_DISC_JP, path) || skies_voices_borrows(path);
}

static void keep(void *context, const char *path, size_t size, const SkiesOverlaySource *ops, void *source) {
    Import *import = context;
    Kept *kept;
    if (import->count == import->room) {
        const size_t room = import->room != 0 ? import->room * 2 : 512;
        Kept *files = realloc(import->files, room * sizeof(*files));
        if (files == NULL) {
            import->failed = 1;
            free(source);
            return;
        }
        import->files = files;
        import->room = room;
    }
    kept = &import->files[import->count];
    kept->path = malloc(strlen(path) + 1);
    if (kept->path == NULL) {
        import->failed = 1;
        free(source);
        return;
    }
    strcpy(kept->path, path);
    kept->size = (uint32_t)size;
    kept->at = 0;
    kept->ops = *ops;
    kept->source = source;
    import->count++;
}

/* --------------------------------------------------------------------------- */
/* The file table */

/* Lays the files out after the table and writes the table: 12-byte entries (a folder's kind
 * and name, its parent, and the entry it ends at; a file's name, place and size), then the
 * names. The files come in the disc's order, each folder's together. */
static int build_table(Import *import) {
    enum { DEPTH = 8 };
    uint32_t folders[DEPTH] = {0};
    char open[1024] = "";
    int depth = 0;
    uint32_t entries = 1, names = 1, name_at = 0, at;
    uint8_t *entry;
    size_t i;

    /* Room for every folder a path could open; the spare is given back below. */
    for (i = 0; i < import->count; i++) {
        const char *p;
        entries++;
        for (p = import->files[i].path + 1; *p != 0; p++) {
            entries += *p == '/';
        }
        names += (uint32_t)strlen(import->files[i].path) + 1;
    }
    uint8_t *table = calloc(entries, 12);
    char *text = calloc(names, 1);
    if (table == NULL || text == NULL) {
        free(table);
        free(text);
        return 0;
    }
    name_at = 1; /* the root's empty name */
    entries = 1;
    for (i = 0; i < import->count; i++) {
        const char *path = import->files[i].path;
        const char *name;
        /* Close the folders this file is not in. */
        while (depth > 0 && !(strncmp(path, open, strlen(open)) == 0 && path[strlen(open)] == '/')) {
            put32(table + folders[--depth] * 12 + 8, entries);
            *strrchr(open, '/') = 0;
        }
        /* Open those it is in. */
        for (name = path + strlen(open) + 1; strchr(name, '/') != NULL; name = strchr(name, '/') + 1) {
            const size_t length = (size_t)(strchr(name, '/') - name);
            if (depth == DEPTH || (size_t)(name - path) + length >= sizeof(open)) {
                free(table);
                free(text);
                return 0;
            }
            entry = table + entries * 12;
            put32(entry, 0x01000000u | name_at);
            put32(entry + 4, depth > 0 ? folders[depth - 1] : 0);
            memcpy(text + name_at, name, length);
            name_at += (uint32_t)length + 1;
            folders[depth++] = entries++;
            memcpy(open, path, (size_t)(name - path) + length);
            open[(size_t)(name - path) + length] = 0;
        }
        entry = table + entries++ * 12;
        put32(entry, name_at);
        put32(entry + 8, import->files[i].size);
        strcpy(text + name_at, name);
        name_at += (uint32_t)strlen(name) + 1;
        import->files[i].at = entries - 1; /* the entry, until its place is known */
    }
    while (depth > 0) {
        put32(table + folders[--depth] * 12 + 8, entries);
    }
    table[0] = 1;
    put32(table + 8, entries);

    import->table_size = entries * 12 + name_at;
    import->table = malloc(import->table_size);
    if (import->table != NULL) {
        at = aligned(DOL_AT + (uint32_t)import->dol_size, FILE_ALIGN) + import->table_size;
        for (i = 0; i < import->count; i++) {
            Kept *file = &import->files[i];
            at = aligned(at, FILE_ALIGN);
            put32(table + file->at * 12 + 4, at);
            file->at = at;
            at += file->size;
        }
        memcpy(import->table, table, entries * 12);
        memcpy(import->table + entries * 12, text, name_at);
    }
    free(table);
    free(text);
    return import->table != NULL;
}

/* --------------------------------------------------------------------------- */
/* Writing and comparing */

static int fail(Import *import, const char *why) {
    if (import->result->error[0] == 0 && !import->result->cancelled) {
        snprintf(import->result->error, sizeof(import->result->error), "%s", why);
    }
    return 0;
}

static int step(Import *import, uint64_t bytes) {
    import->done += bytes;
    if (import->progress != NULL &&
        !import->progress(import->context, import->total != 0 ? (float)import->done / (float)import->total : 0.0f)) {
        import->result->cancelled = 1;
        return 0;
    }
    return 1;
}

/* `kept`'s bytes from the original; the caller frees them. */
static uint8_t *read_kept(const Kept *kept) {
    uint8_t *data = malloc(kept->size != 0 ? kept->size : 1);
    void *file = data != NULL ? kept->ops.open(kept->source) : NULL;
    if (file == NULL || kept->ops.read(file, data, kept->size) != (int64_t)kept->size) {
        free(data);
        data = NULL;
    }
    if (file != NULL) {
        kept->ops.close(file);
    }
    return data;
}

/* Zeroes up to `at`, then `size` bytes. */
static int write_at(SDL_IOStream *io, uint32_t *position, uint32_t at, const void *data, size_t size) {
    static const uint8_t zeros[SECTOR];
    while (*position < at) {
        const size_t gap = at - *position < sizeof(zeros) ? at - *position : sizeof(zeros);
        if (SDL_WriteIO(io, zeros, gap) != gap) {
            return 0;
        }
        *position += (uint32_t)gap;
    }
    if (size != 0 && SDL_WriteIO(io, data, size) != size) {
        return 0;
    }
    *position += (uint32_t)size;
    return 1;
}

static int write_image(Import *import, const uint8_t *boot, const char *path) {
    static const char full[] = "The import couldn't be written: is there room on the drive?";
    const uint32_t table_at = aligned(DOL_AT + (uint32_t)import->dol_size, FILE_ALIGN);
    uint32_t position = 0;
    size_t i;
    int ok;
    SDL_IOStream *io = SDL_IOFromFile(path, "wb");

    if (io == NULL) {
        skies_log(SKIES_LOG_WARNING, MODULE, "cannot write %s: %s", path, SDL_GetError());
        return fail(import, full);
    }
    ok = write_at(io, &position, 0, boot, SKIES_DISC_BOOT_SIZE) &&
         write_at(io, &position, DOL_AT, import->dol, import->dol_size) &&
         write_at(io, &position, table_at, import->table, import->table_size);
    for (i = 0; ok && i < import->count; i++) {
        const Kept *kept = &import->files[i];
        uint8_t *data = read_kept(kept);
        if (data == NULL) {
            SDL_CloseIO(io);
            skies_log(SKIES_LOG_WARNING, MODULE, "cannot read %s from the disc", kept->path);
            return fail(import, "The disc couldn't be read to the end: is the image complete?");
        }
        ok = write_at(io, &position, kept->at, data, kept->size);
        free(data);
        if (ok && !step(import, kept->size)) {
            SDL_CloseIO(io);
            return 0;
        }
    }
    ok = ok && write_at(io, &position, aligned(position, SECTOR), NULL, 0);
    import->result->bytes = position;
    if (!SDL_CloseIO(io) || !ok) { /* the last bytes are written as it closes */
        return fail(import, full);
    }
    return 1;
}

/* Reads the import back as the game will and compares it with the original: the player may
 * put the original away on the strength of it. */
static int compare_image(Import *import, const char *path) {
    static const char differs[] = "The import didn't read back the same as the disc, so it was thrown away.";
    SkiesDisc *copy = skies_disc_open(path);
    size_t i, size = 0;
    uint8_t *dol;
    int same;

    if (copy == NULL) {
        return fail(import, differs);
    }
    dol = skies_disc_read_dol(copy, &size);
    same = dol != NULL && size == import->dol_size && memcmp(dol, import->dol, size) == 0;
    free(dol);
    for (i = 0; same && i < import->count; i++) {
        const Kept *kept = &import->files[i];
        uint8_t *original = read_kept(kept);
        uint8_t *copied = skies_disc_read(copy, kept->path, &size);
        same = original != NULL && copied != NULL && size == kept->size && memcmp(original, copied, size) == 0;
        if (!same) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s differs in the import", kept->path);
        }
        free(original);
        free(copied);
        if (same && !step(import, kept->size)) {
            break;
        }
    }
    skies_disc_close(copy);
    return !import->result->cancelled && (same || fail(import, differs));
}

static int run(Import *import, SkiesDisc *disc, const char *id, const char *to) {
    uint8_t boot[SKIES_DISC_BOOT_SIZE];
    const size_t length = strlen(to) + sizeof(".importing");
    char *staging;
    size_t i;
    int ok;

    if (!skies_disc_read_boot(disc, boot) || memcmp(boot, id, 6) != 0) {
        return fail(import, "This isn't the disc the import is for.");
    }
    import->dol = skies_disc_read_dol(disc, &import->dol_size);
    skies_disc_files(disc, strcmp(id, SKIES_DISC_JP) == 0 ? wanted_jp : wanted_eu, keep, import);
    if (import->dol == NULL || import->count == 0) {
        return fail(import, "The disc couldn't be read.");
    }
    if (import->failed || !build_table(import)) {
        return fail(import, "There isn't enough memory to import the disc.");
    }
    for (i = 0; i < import->count; i++) {
        import->total += 2 * (uint64_t)import->files[i].size;
    }
    import->result->files = (int)import->count;

    memset(boot + MARK_AT, 0, MARK_SIZE);
    memcpy(boot + MARK_AT, MARK, sizeof(MARK));
    put32(boot + MARK_AT + MARK_SIZE, SKIES_DISC_IMPORT_VERSION);
    put32(boot + 0x420, DOL_AT);
    put32(boot + 0x424, aligned(DOL_AT + (uint32_t)import->dol_size, FILE_ALIGN));
    put32(boot + 0x428, import->table_size);
    put32(boot + 0x42C, import->table_size);

    staging = malloc(length);
    if (staging == NULL) {
        return fail(import, "There isn't enough memory to import the disc.");
    }
    snprintf(staging, length, "%s.importing", to);
    ok = write_image(import, boot, staging) && compare_image(import, staging);
    if (ok && !SDL_RenamePath(staging, to)) {
        skies_log(SKIES_LOG_WARNING, MODULE, "cannot rename %s: %s", staging, SDL_GetError());
        ok = fail(import, "The import couldn't be put in its place.");
    }
    if (!ok) {
        SDL_RemovePath(staging);
    }
    free(staging);
    return ok;
}

int skies_disc_import(const char *id, const char *from, const char *to, SkiesDiscImportProgress progress,
                      void *context, SkiesDiscImportResult *result) {
    Import import;
    SkiesDisc *disc;
    size_t i;
    int ok;

    memset(result, 0, sizeof(*result));
    memset(&import, 0, sizeof(import));
    import.progress = progress;
    import.context = context;
    import.result = result;
    if (skies_disc_import_version(from) != 0) {
        return fail(&import, "This is an import already: choose the original disc image to import again.");
    }
    disc = skies_disc_open(from);
    if (disc == NULL) {
        return fail(&import, "The disc image doesn't open.");
    }
    ok = run(&import, disc, id, to);
    for (i = 0; i < import.count; i++) {
        free(import.files[i].path);
        free(import.files[i].source);
    }
    free(import.files);
    free(import.table);
    free(import.dol);
    skies_disc_close(disc);
    if (ok) {
        skies_log(SKIES_LOG_INFO, MODULE, "imported %s: %d files, %.1f MB in %s", skies_disc_name(id), result->files,
                  (double)result->bytes / 1e6, to);
    } else if (!result->cancelled) {
        skies_log(SKIES_LOG_WARNING, MODULE, "importing %s failed: %s", skies_disc_name(id), result->error);
    }
    return ok;
}

int skies_import_discs(const char *folder, const char *eu, const char *jp) {
    const char *const discs[][2] = {{SKIES_DISC_EU, eu}, {SKIES_DISC_JP, jp}};
    int i, given = 0, imported = 0;
    if (!SDL_CreateDirectory(folder)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "cannot make %s: %s", folder, SDL_GetError());
        return 0;
    }
    for (i = 0; i < 2; i++) {
        SkiesDiscImportResult result;
        char to[1024];
        if (discs[i][1] == NULL) {
            continue;
        }
        given++;
        snprintf(to, sizeof(to), "%s/%s", folder, skies_disc_import_name(discs[i][0]));
        imported += skies_disc_import(discs[i][0], discs[i][1], to, NULL, NULL, &result);
    }
    if (given == 0) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--import-discs needs --eu-disc, --jp-disc or both");
    }
    return given != 0 && imported == given;
}
