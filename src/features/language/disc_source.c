/*
 * Other discs beside the one the game runs from (disc_source.h, decision 0046).
 *
 * Each disc is opened with nod, as aurora opens the US one, and read through SDL so that a
 * disc the Android file picker gave as a content:// address opens too. Its files are lent
 * to aurora's DVD overlay by FST index: each open asks nod for a file handle of its own,
 * under the disc's lock, since aurora's DVD worker may open files while another is read.
 */

#include "disc_import.h"
#include "disc_source.h"

#include "platform.h"

#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_mutex.h>

#include <nod.h>

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::disc"

struct SkiesDisc {
    const char *id;
    const char *name;    /* "the European disc" */
    const char *title;   /* the game, as the disc names it, for a wrong-disc message */
    char path[1024];
    int tried;           /* opened, or failed and reported */
    struct NodHandle *disc;
    struct NodHandle *partition;
    SDL_Mutex *open_lock;
};

static SkiesDisc discs[] = {
    {.id = SKIES_DISC_EU, .name = "the European disc", .title = "Skies of Arcadia Legends, Europe"},
    {.id = SKIES_DISC_JP, .name = "the Japanese disc", .title = "Eternal Arcadia Legends, Japan"},
};
#define DISC_COUNT ((int)(sizeof(discs) / sizeof(discs[0])))

static SkiesDisc *find(const char *id) {
    int i;
    for (i = 0; id != NULL && i < DISC_COUNT; i++) {
        if (strcmp(discs[i].id, id) == 0) {
            return &discs[i];
        }
    }
    return NULL;
}

int skies_disc_same_text(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (tolower((unsigned char)a[i]) != tolower((unsigned char)b[i])) {
            return 0;
        }
        if (a[i] == 0) {
            return 1;
        }
    }
    return 1;
}

void skies_disc_configure(const char *id, const char *path) {
    SkiesDisc *disc = find(id);
    if (disc != NULL && !disc->tried) {
        snprintf(disc->path, sizeof(disc->path), "%s", path != NULL ? path : "");
    }
}

const char *skies_disc_path(const char *id) {
    const SkiesDisc *disc = find(id);
    return disc != NULL ? disc->path : "";
}

const char *skies_disc_name(const char *id) {
    const SkiesDisc *disc = find(id);
    return disc != NULL ? disc->name : "another disc";
}

/* --------------------------------------------------------------------------- */
/* Opening */

static int64_t stream_read_at(void *io, uint64_t offset, void *out, size_t length) {
    size_t total = 0;
    if (offset > (uint64_t)INT64_MAX || SDL_SeekIO(io, (Sint64)offset, SDL_IO_SEEK_SET) < 0) {
        return -1;
    }
    while (total < length) {
        const size_t got = SDL_ReadIO(io, (uint8_t *)out + total, length - total);
        if (got == 0) {
            break;
        }
        total += got;
    }
    return (int64_t)total;
}

static int64_t stream_length(void *io) { return (int64_t)SDL_GetIOSize(io); }

static void stream_close(void *io) { SDL_CloseIO(io); }

/* Whether a disc with this game id is one of the game's: the US one, or one above. */
static int is_game(const char *game_id) {
    int i;
    for (i = 0; i < DISC_COUNT; i++) {
        if (memcmp(game_id, discs[i].id, 6) == 0) {
            return 1;
        }
    }
    return memcmp(game_id, SKIES_DISC_US, 6) == 0;
}

/* Opens the image at `path` with nod and checks its game id (any of the game's when `id` is
 * NULL); logs why not unless `quiet`. */
static struct NodHandle *open_image(const char *path, const char *id, const char *title, int quiet) {
    SDL_IOStream *io = SDL_IOFromFile(path, "rb");
    struct NodHandle *image = NULL;
    NodDiscStream stream;
    NodDiscHeader header;

    if (io == NULL) {
        if (!quiet) {
            skies_log(SKIES_LOG_WARNING, MODULE, "cannot open %s", path);
        }
        return NULL;
    }
    stream.user_data = io;
    stream.read_at = stream_read_at;
    stream.stream_len = stream_length;
    stream.close = stream_close; /* nod closes it, whether or not the disc opens */
    if (nod_disc_open_stream(&stream, NULL, &image) != NOD_RESULT_OK) {
        const char *why = nod_error_message();
        if (!quiet) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s is not a disc image nod can read%s%s", path, why ? ": " : "",
                      why ? why : "");
        }
        return NULL;
    }
    memset(&header, 0, sizeof(header));
    if (nod_disc_header(image, &header) != NOD_RESULT_OK ||         (id != NULL ? memcmp(header.game_id, id, 6) != 0 : !is_game(header.game_id))) {
        if (!quiet) {
            skies_log(SKIES_LOG_WARNING, MODULE, "%s is %.6s, not %s (%s)", path, header.game_id,
                      id != NULL ? id : SKIES_DISC_US, title);
        }
        nod_free(image);
        return NULL;
    }
    return image;
}

int skies_disc_check(const char *id, const char *path) {
    const SkiesDisc *disc = find(id);
    struct NodHandle *image = disc != NULL && path != NULL ? open_image(path, disc->id, disc->title, 1) : NULL;
    if (image == NULL) {
        return 0;
    }
    nod_free(image);
    return 1;
}

/* Opens `disc`'s path and its data partition, checked to be the disc `id` (NULL: any of the
 * game's). */
static int open_disc(SkiesDisc *disc, const char *id) {
    disc->disc = open_image(disc->path, id, disc->title, 0);
    if (disc->disc == NULL) {
        return 0;
    }
    if (nod_disc_open_partition_kind(disc->disc, NOD_PARTITION_KIND_DATA, NULL, &disc->partition) != NOD_RESULT_OK) {
        skies_log(SKIES_LOG_WARNING, MODULE, "%s has no data partition", disc->path);
        nod_free(disc->disc);
        disc->disc = NULL;
        disc->partition = NULL;
        return 0;
    }
    disc->open_lock = SDL_CreateMutex();
    skies_log(SKIES_LOG_INFO, MODULE, "%s: %s", disc->name, disc->path);
    return 1;
}

SkiesDisc *skies_disc_get(const char *id) {
    SkiesDisc *disc = find(id);
    if (disc == NULL || disc->path[0] == 0) {
        return NULL;
    }
    if (!disc->tried) {
        disc->tried = 1;
        if (open_disc(disc, disc->id)) {
            const int version = skies_disc_import_version(disc->path);
            if (version != 0 && version < SKIES_DISC_IMPORT_VERSION) {
                skies_log(SKIES_LOG_WARNING, MODULE, "%s was imported by an older version and lacks files this one "
                          "reads: import it again from the full image", disc->path);
            }
        }
    }
    return disc->partition != NULL ? disc : NULL;
}

SkiesDisc *skies_disc_open(const char *path) {
    SkiesDisc *disc = calloc(1, sizeof(*disc));
    if (disc == NULL) {
        return NULL;
    }
    disc->name = "the GameCube disc";
    disc->title = "Skies of Arcadia Legends";
    snprintf(disc->path, sizeof(disc->path), "%s", path != NULL ? path : "");
    if (!open_disc(disc, NULL)) {
        free(disc);
        return NULL;
    }
    return disc;
}

void skies_disc_close(SkiesDisc *disc) {
    if (disc != NULL) {
        nod_free(disc->partition);
        nod_free(disc->disc);
        SDL_DestroyMutex(disc->open_lock);
        free(disc);
    }
}

/* --------------------------------------------------------------------------- */
/* The files it lends */

/* What aurora's userData holds for a lent file: the disc and the file's FST index. */
typedef struct Lent {
    SkiesDisc *disc;
    uint32_t index;
} Lent;

static void *lent_open(void *source) {
    const Lent *lent = source;
    struct NodHandle *file = NULL;
    SDL_LockMutex(lent->disc->open_lock);
    if (nod_partition_open_file(lent->disc->partition, lent->index, &file) != NOD_RESULT_OK) {
        file = NULL;
    }
    SDL_UnlockMutex(lent->disc->open_lock);
    return file;
}

static void lent_close(void *handle) { nod_free(handle); }

static int64_t lent_read(void *handle, uint8_t *buffer, size_t length) {
    size_t total = 0;
    while (total < length) {
        int64_t got = nod_read(handle, buffer + total, length - total);
        if (got < 0) {
            return total != 0 ? (int64_t)total : -1;
        }
        if (got == 0) {
            break;
        }
        total += (size_t)got;
    }
    return (int64_t)total;
}

static int64_t lent_seek(void *handle, int64_t offset, int32_t whence) { return nod_seek(handle, offset, whence); }

static const SkiesOverlaySource lent_ops = {lent_open, lent_close, lent_read, lent_seek};

typedef struct Walk {
    char folders[8][256]; /* the folder names down to the node */
    uint32_t ends[8];     /* the FST index each folder ends at */
    int depth;
    SkiesDisc *disc;
    SkiesDiscWanted wanted;
    SkiesLanguageFileVisitor visit;
    void *context;
    int lent;
} Walk;

static uint32_t walk_node(uint32_t index, NodNodeKind kind, const char *name, uint32_t size, void *user) {
    Walk *walk = user;
    char path[1024];
    size_t n = 0;
    int i;

    while (walk->depth > 0 && index >= walk->ends[walk->depth - 1]) {
        walk->depth--;
    }
    if (index == 0) { /* the root */
        return 1;
    }
    for (i = 0; i < walk->depth; i++) {
        n += (size_t)snprintf(path + n, sizeof(path) - n, "/%s", walk->folders[i]);
    }
    snprintf(path + n, sizeof(path) - n, "/%s", name);
    if (kind == NOD_NODE_KIND_DIRECTORY) {
        if (walk->depth < 8) {
            snprintf(walk->folders[walk->depth], sizeof(walk->folders[0]), "%s", name);
            walk->ends[walk->depth++] = size;
            return index + 1;
        }
        return size; /* deeper than the disc goes: skip it */
    }
    if (walk->wanted(path)) {
        /* Kept for the rest of the run: aurora holds it as the file's userData. */
        Lent *lent = malloc(sizeof(*lent));
        if (lent != NULL) {
            lent->disc = walk->disc;
            lent->index = index;
            walk->visit(walk->context, path, size, &lent_ops, lent);
            walk->lent++;
        }
    }
    return index + 1;
}

int skies_disc_files(SkiesDisc *disc, SkiesDiscWanted wanted, SkiesLanguageFileVisitor visit, void *context) {
    Walk walk;
    if (disc == NULL || disc->partition == NULL) {
        return 0;
    }
    memset(&walk, 0, sizeof(walk));
    walk.disc = disc;
    walk.wanted = wanted;
    walk.visit = visit;
    walk.context = context;
    nod_partition_iterate_fst(disc->partition, walk_node, &walk);
    return walk.lent;
}

/* --------------------------------------------------------------------------- */
/* Reading a file whole */

typedef struct Find {
    char folders[8][256];
    uint32_t ends[8];
    int depth;
    const char *wanted; /* "/field/me002a.sct" */
    uint32_t index;
    uint32_t size;
} Find;

static uint32_t find_node(uint32_t index, NodNodeKind kind, const char *name, uint32_t size, void *user) {
    Find *find = user;
    char path[1024];
    size_t n = 0;
    int i;

    while (find->depth > 0 && index >= find->ends[find->depth - 1]) {
        find->depth--;
    }
    if (index == 0) {
        return 1;
    }
    for (i = 0; i < find->depth; i++) {
        n += (size_t)snprintf(path + n, sizeof(path) - n, "/%s", find->folders[i]);
    }
    snprintf(path + n, sizeof(path) - n, "/%s", name);
    if (kind == NOD_NODE_KIND_DIRECTORY) {
        if (find->depth < 8 && skies_disc_same_text(find->wanted, path, strlen(path)) &&
            find->wanted[strlen(path)] == '/') {
            snprintf(find->folders[find->depth], sizeof(find->folders[0]), "%s", name);
            find->ends[find->depth++] = size;
            return index + 1;
        }
        return size; /* not on the way to the file */
    }
    if (skies_disc_same_text(find->wanted, path, sizeof(path))) {
        find->index = index;
        find->size = size;
        return NOD_FST_STOP;
    }
    return index + 1;
}

/* The FST index and size of `disc`'s file at `path` (from the root, in any case); 0 when it
 * has none. */
static int locate(SkiesDisc *disc, const char *path, uint32_t *index, uint32_t *size) {
    Find find;
    char wanted[1024];

    if (disc == NULL || disc->partition == NULL || path == NULL) {
        return 0;
    }
    snprintf(wanted, sizeof(wanted), "%s%s", path[0] == '/' ? "" : "/", path);
    memset(&find, 0, sizeof(find));
    find.wanted = wanted;
    find.index = NOD_FST_STOP;
    nod_partition_iterate_fst(disc->partition, find_node, &find);
    if (find.index == NOD_FST_STOP) {
        return 0;
    }
    *index = find.index;
    *size = find.size;
    return 1;
}

int skies_disc_lend(SkiesDisc *disc, const char *path, const char *as, SkiesLanguageFileVisitor visit,
                    void *context) {
    uint32_t index, size;
    Lent *lent;
    if (!locate(disc, path, &index, &size)) {
        return 0;
    }
    /* Kept for the rest of the run: aurora holds it as the file's userData. */
    lent = malloc(sizeof(*lent));
    if (lent == NULL) {
        return 0;
    }
    lent->disc = disc;
    lent->index = index;
    visit(context, as, size, &lent_ops, lent);
    return 1;
}

unsigned char *skies_disc_read(SkiesDisc *disc, const char *path, size_t *length) {
    uint32_t index, size;
    void *file;
    unsigned char *data;

    if (!locate(disc, path, &index, &size)) {
        return NULL;
    }
    Lent lent = {disc, index};
    file = lent_open(&lent);
    if (file == NULL) {
        return NULL;
    }
    data = malloc(size != 0 ? size : 1);
    if (data != NULL && lent_read(file, data, size) != (int64_t)size) {
        free(data);
        data = NULL;
    }
    lent_close(file);
    if (data != NULL) {
        *length = size;
    }
    return data;
}

unsigned char *skies_disc_read_dol(SkiesDisc *disc, size_t *length) {
    NodPartitionMeta meta;
    unsigned char *data;

    if (disc == NULL || disc->partition == NULL) {
        return NULL;
    }
    SDL_LockMutex(disc->open_lock);
    if (nod_partition_meta(disc->partition, &meta) != NOD_RESULT_OK || meta.raw_dol.data == NULL) {
        SDL_UnlockMutex(disc->open_lock);
        return NULL;
    }
    data = malloc(meta.raw_dol.size != 0 ? meta.raw_dol.size : 1);
    if (data != NULL) {
        memcpy(data, meta.raw_dol.data, meta.raw_dol.size);
        *length = meta.raw_dol.size;
    }
    SDL_UnlockMutex(disc->open_lock);
    return data;
}

int skies_disc_read_boot(SkiesDisc *disc, unsigned char out[SKIES_DISC_BOOT_SIZE]) {
    NodPartitionMeta meta;
    int read = 0;

    if (disc == NULL || disc->partition == NULL) {
        return 0;
    }
    SDL_LockMutex(disc->open_lock);
    if (nod_partition_meta(disc->partition, &meta) == NOD_RESULT_OK && meta.raw_boot.data != NULL &&
        meta.raw_bi2.data != NULL && meta.raw_boot.size + meta.raw_bi2.size == SKIES_DISC_BOOT_SIZE) {
        memcpy(out, meta.raw_boot.data, meta.raw_boot.size);
        memcpy(out + meta.raw_boot.size, meta.raw_bi2.data, meta.raw_bi2.size);
        read = 1;
    }
    SDL_UnlockMutex(disc->open_lock);
    return read;
}
