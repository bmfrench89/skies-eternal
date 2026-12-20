/*
 * A patch for a copy of a disc file (fork; docs/modding/files.md, "A copy with a patch").
 *
 * A mod that copies a disc file (`<path>.from`) may change the copy with `<path>.patch`, a
 * list of steps that builds the new file from the disc file's bytes: copy a stretch of them,
 * or add bytes the patch carries. So a mod can ship an edit of a disc file (a room with new
 * walls) carrying only what it made, never the disc's bytes. tools/models/patch.py makes
 * one from the disc file and the edited file.
 *
 * The format, little-endian:
 *   "SKPT", u32 version 1,
 *   u32 source length, u32 source CRC-32 (the disc file, unpacked when it is AKLZ),
 *   u32 result length, u32 result CRC-32,
 *   steps until 0: 1 {u32 source offset; u32 length} copies, 2 {u32 length; bytes} adds.
 * The CRC is zlib's. A patch made for other bytes (another region's disc, another file)
 * is refused, and so is one whose steps run past either file or whose result is not the
 * one it names.
 */

#ifndef SKIES_MOD_PATCH_H
#define SKIES_MOD_PATCH_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* zlib's CRC-32 of `length` bytes. */
unsigned long skies_mod_patch_crc32(const unsigned char *data, size_t length);

/* The patched file (malloc; the caller frees it) and its length, or NULL with `*why` saying
 * what was wrong (a static string). `source` is the disc file's bytes, unpacked. */
unsigned char *skies_mod_patch_apply(const unsigned char *source, size_t source_length, const unsigned char *patch,
                                     size_t patch_length, size_t *result_length, const char **why);

#ifdef __cplusplus
}
#endif

#endif
