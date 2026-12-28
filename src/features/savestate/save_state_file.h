#ifndef SKIES_SAVE_STATE_FILE_H
#define SKIES_SAVE_STATE_FILE_H

/*
 * Save states: a state's file. A header and a small picture, read on
 * their own for the list of slots, then the state itself packed with zstd. The state is checked
 * against the checksum zstd keeps with it, so a damaged file never reaches the game.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SKIES_STATE_PICTURE_WIDTH 320
#define SKIES_STATE_PICTURE_HEIGHT 240
/* RGB, rows from the top; the screen's whole picture whatever its shape (the header has that) */
#define SKIES_STATE_PICTURE_BYTES (SKIES_STATE_PICTURE_WIDTH * SKIES_STATE_PICTURE_HEIGHT * 3)

/* What the game must have on to go on from the state (`needs`). */
#define SKIES_STATE_NEEDS_LIVE_BATTLES 1u

typedef struct SkiesStateHeader {
    char magic[8];
    uint32_t header_size;
    uint32_t frame;
    uint64_t program; /* the first byte of the program in memory */
    uint64_t program_size;
    uint64_t mem1;
    uint8_t build[16]; /* the program's own id: another build has its functions elsewhere */
    char dol[48];
    char version[32]; /* the port's, to say which one saved it */
    char area[64];    /* the place's name, UTF-8; empty where the game has none */
    uint32_t needs;
    uint32_t screen_width; /* the picture's shape; 0 with no picture */
    uint32_t screen_height;
    uint32_t picture_size; /* packed */
    int64_t time; /* seconds since 1970, UTC */
    uint64_t size; /* the state, unpacked */
    uint64_t packed_size;
} SkiesStateHeader;

/* Fills in what marks a header as this format's. */
void skies_state_file_begin(SkiesStateHeader *header);

/* Packs a state into the file: beside it first, then in its place, so the file is never half a
 * state. `picture` is SKIES_STATE_PICTURE_BYTES or NULL. Any thread. Returns whether it was
 * written, having logged why not. */
int skies_state_file_write(const char *path, const SkiesStateHeader *header, const uint8_t *picture,
                           const uint8_t *state);

/* The header, and the picture when `picture` is not NULL (black without one). Returns 1; 0 when
 * there is no file; -1 when it is no state of this format, or is damaged. */
int skies_state_file_peek(const char *path, SkiesStateHeader *header, uint8_t *picture);

/* The header and the state, unpacked and checked: a block the caller frees, or NULL. */
uint8_t *skies_state_file_read(const char *path, SkiesStateHeader *header);

#ifdef __cplusplus
}
#endif

#endif
