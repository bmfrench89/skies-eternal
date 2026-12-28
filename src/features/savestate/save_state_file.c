/*
 * Save states: the file (save_state_file.h has its layout). The state is packed in pieces straight
 * into the file, so packing needs no second block of its size.
 */

#include "save_state_file.h"

#include "../../host/platform.h"

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_timer.h>

#include <zstd.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::state"
#define PIECE ((size_t)1024 * 1024)
#define LEVEL 3 /* 160 MB in 0.4 s to about 25 MB */
#define SIZE_MAX_SANE ((uint64_t)1024 * 1024 * 1024)

static const char Magic[8] = {'S', 'K', 'S', 'T', 'A', 'T', 'E', '3'};

void skies_state_file_begin(SkiesStateHeader *header) {
    memset(header, 0, sizeof(*header));
    memcpy(header->magic, Magic, sizeof(Magic));
    header->header_size = sizeof(*header);
}

/* Packs `size` bytes on from the file's place. Returns the bytes written, or 0. */
static uint64_t pack(SDL_IOStream *file, const uint8_t *data, size_t size) {
    ZSTD_CCtx *context = ZSTD_createCCtx();
    uint8_t *out = malloc(PIECE);
    ZSTD_inBuffer in = {data, size, 0};
    uint64_t written = 0;
    size_t left = 1;
    int ok = context != NULL && out != NULL;
    if (ok) {
        ZSTD_CCtx_setParameter(context, ZSTD_c_compressionLevel, LEVEL);
        ZSTD_CCtx_setParameter(context, ZSTD_c_checksumFlag, 1);
        ZSTD_CCtx_setPledgedSrcSize(context, size);
    }
    while (ok && left != 0) {
        ZSTD_outBuffer piece = {out, PIECE, 0};
        left = ZSTD_compressStream2(context, &piece, &in, ZSTD_e_end);
        ok = !ZSTD_isError(left) && SDL_WriteIO(file, out, piece.pos) == piece.pos;
        written += piece.pos;
    }
    free(out);
    ZSTD_freeCCtx(context);
    return ok ? written : 0;
}

/* Unpacks `packed` bytes of the file to exactly `size` bytes, their checksum checked. */
static int unpack(SDL_IOStream *file, uint64_t packed, uint8_t *data, size_t size) {
    ZSTD_DCtx *context = ZSTD_createDCtx();
    uint8_t *in = malloc(PIECE);
    ZSTD_outBuffer out = {data, size, 0};
    size_t left = 1;
    int ok = context != NULL && in != NULL;
    while (ok && packed != 0) {
        ZSTD_inBuffer piece = {in, packed < PIECE ? (size_t)packed : PIECE, 0};
        ok = SDL_ReadIO(file, in, piece.size) == piece.size;
        packed -= piece.size;
        while (ok && piece.pos < piece.size) {
            const size_t in_before = piece.pos, out_before = out.pos;
            left = ZSTD_decompressStream(context, &out, &piece);
            ok = !ZSTD_isError(left) && (piece.pos != in_before || out.pos != out_before);
        }
    }
    free(in);
    ZSTD_freeDCtx(context);
    return ok && left == 0 && out.pos == size;
}

int skies_state_file_write(const char *path, const SkiesStateHeader *header, const uint8_t *picture,
                           const uint8_t *state) {
    const Uint64 begun = SDL_GetTicksNS();
    SkiesStateHeader filled = *header;
    const size_t length = strlen(path) + sizeof(".new");
    char *beside = malloc(length);
    SDL_IOStream *file;
    int ok;
    if (beside == NULL) {
        return 0;
    }
    snprintf(beside, length, "%s.new", path);
    file = SDL_IOFromFile(beside, "wb");
    ok = file != NULL && SDL_WriteIO(file, &filled, sizeof(filled)) == sizeof(filled);
    if (ok && picture != NULL) {
        filled.picture_size = (uint32_t)pack(file, picture, SKIES_STATE_PICTURE_BYTES);
        ok = filled.picture_size != 0;
    } else {
        filled.picture_size = filled.screen_width = filled.screen_height = 0;
    }
    if (ok) {
        filled.packed_size = pack(file, state, (size_t)filled.size);
        ok = filled.packed_size != 0;
    }
    /* The sizes are known only now. */
    ok = ok && SDL_SeekIO(file, 0, SDL_IO_SEEK_SET) == 0 && SDL_WriteIO(file, &filled, sizeof(filled)) == sizeof(filled);
    if (file != NULL) {
        ok = SDL_CloseIO(file) && ok;
    }
    ok = ok && SDL_RenamePath(beside, path);
    if (ok) {
        skies_log(SKIES_LOG_INFO, MODULE, "%s written in %.1f ms: %llu bytes packed to %llu", path,
                  (double)(SDL_GetTicksNS() - begun) / 1e6, (unsigned long long)filled.size,
                  (unsigned long long)filled.packed_size);
    } else {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s could not be written: %s", path, SDL_GetError());
        if (file != NULL) {
            SDL_RemovePath(beside);
        }
    }
    free(beside);
    return ok;
}

/* Opens the file and reads its header: 1, 0 (no file) or -1 (not one of these). */
static int open_state(const char *path, SkiesStateHeader *header, SDL_IOStream **file) {
    Sint64 size;
    *file = NULL;
    if (!SDL_GetPathInfo(path, NULL)) {
        return 0;
    }
    *file = SDL_IOFromFile(path, "rb");
    if (*file == NULL) {
        return -1;
    }
    size = SDL_GetIOSize(*file);
    if (SDL_ReadIO(*file, header, sizeof(*header)) == sizeof(*header) &&
        memcmp(header->magic, Magic, sizeof(Magic)) == 0 && header->header_size == sizeof(*header) &&
        header->size != 0 && header->size <= SIZE_MAX_SANE && header->packed_size <= SIZE_MAX_SANE &&
        (uint64_t)size == sizeof(*header) + header->picture_size + header->packed_size) {
        header->dol[sizeof(header->dol) - 1] = '\0';
        header->version[sizeof(header->version) - 1] = '\0';
        return 1;
    }
    SDL_CloseIO(*file);
    *file = NULL;
    return -1;
}

int skies_state_file_peek(const char *path, SkiesStateHeader *header, uint8_t *picture) {
    SDL_IOStream *file;
    const int found = open_state(path, header, &file);
    if (picture != NULL) {
        memset(picture, 0, SKIES_STATE_PICTURE_BYTES);
    }
    if (found != 1) {
        return found;
    }
    if (picture != NULL && header->picture_size != 0 &&
        !unpack(file, header->picture_size, picture, SKIES_STATE_PICTURE_BYTES)) {
        memset(picture, 0, SKIES_STATE_PICTURE_BYTES);
        header->screen_width = header->screen_height = 0;
    }
    SDL_CloseIO(file);
    return 1;
}

uint8_t *skies_state_file_read(const char *path, SkiesStateHeader *header) {
    const Uint64 begun = SDL_GetTicksNS();
    SDL_IOStream *file;
    uint8_t *state;
    if (open_state(path, header, &file) != 1) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s is missing or is no state", path);
        return NULL;
    }
    state = malloc((size_t)header->size);
    if (state == NULL || SDL_SeekIO(file, header->picture_size, SDL_IO_SEEK_CUR) < 0 ||
        !unpack(file, header->packed_size, state, (size_t)header->size)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "%s is damaged", path);
        free(state);
        state = NULL;
    } else {
        skies_log(SKIES_LOG_INFO, MODULE, "%s read in %.1f ms", path, (double)(SDL_GetTicksNS() - begun) / 1e6);
    }
    SDL_CloseIO(file);
    return state;
}
