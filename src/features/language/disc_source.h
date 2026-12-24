/*
 * Other discs beside the one the game runs from (decision 0046, docs/language.md).
 *
 * A second disc only lends files: the European disc (GEAP8P) its languages' scripts and
 * font, the Japanese disc (GEAJ8P) its voices and its language. Each disc is named by its
 * game id, given a path once (--eu-disc, --jp-disc), and opened on first use; the language
 * and the voices then share the one open disc. Its files reach aurora's DVD overlay through
 * mod_files.c, each with the callbacks below. An imported disc (disc_import.h) holds only
 * those files and opens here like the disc it was made from.
 *
 * The game thread configures, opens and walks; aurora's DVD worker calls a lent file's
 * callbacks (each open on a handle of its own, under the disc's lock).
 */

#ifndef SKIES_DISC_SOURCE_H
#define SKIES_DISC_SOURCE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SKIES_DISC_US "GEAE8P" /* Skies of Arcadia Legends, USA */
#define SKIES_DISC_EU "GEAP8P" /* Skies of Arcadia Legends, Europe */
#define SKIES_DISC_JP "GEAJ8P" /* Eternal Arcadia Legends, Japan */

/* A file another disc lends: aurora's overlay callbacks for it and what they open. */
typedef struct SkiesOverlaySource {
    void *(*open)(void *source);
    void (*close)(void *handle);
    int64_t (*read)(void *handle, uint8_t *buffer, size_t length);
    int64_t (*seek)(void *handle, int64_t offset, int32_t whence);
} SkiesOverlaySource;

/* Hands one lent file to the overlay (mod_files.c's gathering). */
typedef void (*SkiesLanguageFileVisitor)(void *context, const char *disc_path, size_t size,
                                         const SkiesOverlaySource *ops, void *source);

/* Whether a file of the disc ("/field/a002a.sct") is lent. */
typedef int (*SkiesDiscWanted)(const char *disc_path);

typedef struct SkiesDisc SkiesDisc;

/* Where the disc with game id `id` is (SKIES_DISC_EU, SKIES_DISC_JP); NULL or "" forgets
 * it. Before skies_disc_get. */
void skies_disc_configure(const char *id, const char *path);

/* The path configured for `id`, or "" for none. */
const char *skies_disc_path(const char *id);

/* The disc with game id `id`, opened on the first call and checked to be that disc;
 * NULL when no path was given or it cannot be used (the log says why, once). */
SkiesDisc *skies_disc_get(const char *id);

/* A disc of the game from any region, opened on its own for a tool that reads the disc the
 * game itself runs from (the Dreamcast texture import); NULL when it cannot be used (the log
 * says why). The caller closes it, once nothing it lent is open. Any thread. */
SkiesDisc *skies_disc_open(const char *path);
void skies_disc_close(SkiesDisc *disc);

/* Whether the image at `path` opens and is the disc with game id `id` (the launcher's
 * check; it opens and closes the image, any thread). */
int skies_disc_check(const char *id, const char *path);

/* "the European disc", "the Japanese disc": for messages. */
const char *skies_disc_name(const char *id);

/* Hands every file of `disc` that `wanted` accepts to `visit`. Returns how many. The source
 * each is visited with comes from malloc: aurora keeps it, another caller frees it. */
int skies_disc_files(SkiesDisc *disc, SkiesDiscWanted wanted, SkiesLanguageFileVisitor visit, void *context);

/* Hands `disc`'s file at `path` (from the root, in any case) to `visit` as the disc file `as`
 * ("/battle/commandf.mld" as "/battle/command.mld"). Returns 0 when the disc has no such file. */
int skies_disc_lend(SkiesDisc *disc, const char *path, const char *as, SkiesLanguageFileVisitor visit,
                    void *context);

/* A whole file of `disc` (a path from the root, "field/me002a.sct", in any case), as the disc
 * holds it (not unpacked); the caller frees it. NULL when the disc has no such file. */
unsigned char *skies_disc_read(SkiesDisc *disc, const char *path, size_t *length);

/* A copy of `disc`'s main.dol; the caller frees it. NULL when it cannot be read. */
unsigned char *skies_disc_read_dol(SkiesDisc *disc, size_t *length);

/* The first SKIES_DISC_BOOT_SIZE bytes of `disc`: its header and region information. Returns 0
 * when they cannot be read. */
#define SKIES_DISC_BOOT_SIZE 0x2440
int skies_disc_read_boot(SkiesDisc *disc, unsigned char out[SKIES_DISC_BOOT_SIZE]);

/* Case-insensitive comparison of the first `n` bytes, stopping at a NUL: disc paths differ
 * in case between regions (the US disc's ..._L.dsp is ..._l.dsp elsewhere). */
int skies_disc_same_text(const char *a, const char *b, size_t n);

#ifdef __cplusplus
}
#endif

#endif
