/*
 * Importing a second disc once (docs/language.md, "Importing a disc").
 *
 * The European and Japanese discs only lend files (decision 0046), and few of them: the
 * import copies those files, the executable and the header into a small file of its own, and
 * the original image is no longer read. The file is a plain GameCube disc image with a short
 * file table, so everything that reads the original (disc_source.h) reads it unchanged. The
 * game cannot run from it.
 */

#ifndef SKIES_DISC_IMPORT_H
#define SKIES_DISC_IMPORT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Which files an import holds. Raise it when the port starts to read another file of a second
 * disc (skies_language_borrows, skies_voices_borrows): older imports then say so. */
#define SKIES_DISC_IMPORT_VERSION 1

/* The extension: not a disc image's, so nothing that looks for the game's disc takes one. */
#define SKIES_DISC_IMPORT_EXTENSION ".skiesdisc"

typedef struct SkiesDiscImportResult {
    int files;       /* files kept */
    uint64_t bytes;  /* the import's size */
    int cancelled;
    char error[256]; /* why it failed, or "" */
} SkiesDiscImportResult;

/* How far the import is, 0 to 1; it stops when this returns 0. On the importing thread. */
typedef int (*SkiesDiscImportProgress)(void *context, float part);

/* Copies what the port uses of the disc `id` (SKIES_DISC_EU, SKIES_DISC_JP) from the image at
 * `from` (a path or an address SDL opens) to `to`, replacing it. The copy is read back and
 * compared with the original before it takes `to`'s place. Returns 1 when it did. Takes some
 * seconds; any thread. */
int skies_disc_import(const char *id, const char *from, const char *to, SkiesDiscImportProgress progress,
                      void *context, SkiesDiscImportResult *result);

/* The SKIES_DISC_IMPORT_VERSION the file at `path` was imported with; 0 when it is no import. */
int skies_disc_import_version(const char *path);

/* --import-discs <folder>: imports the discs --eu-disc and --jp-disc name into `folder`.
 * Returns 1 when each given one was imported. */
int skies_import_discs(const char *folder, const char *eu, const char *jp);

/* The import's file name in its folder, for a disc id. */
const char *skies_disc_import_name(const char *id);

#ifdef __cplusplus
}
#endif

#endif
