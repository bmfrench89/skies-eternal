/*
 * A patch for a copy of a disc file (fork): see mod_patch.h for the format. Pure: bytes in,
 * bytes out, so tests/modding/mod_patch_tests.c runs it on made-up files.
 */

#include "mod_patch.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define VERSION 1u
#define HEADER 24u
#define STEP_END 0u
#define STEP_COPY 1u
#define STEP_ADD 2u

unsigned long skies_mod_patch_crc32(const unsigned char *data, size_t length) {
    static uint32_t table[256];
    static int made;
    uint32_t crc = 0xFFFFFFFFu;

    if (!made) {
        for (uint32_t n = 0; n < 256; n++) {
            uint32_t c = n;
            for (int k = 0; k < 8; k++) {
                c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            }
            table[n] = c;
        }
        made = 1;
    }
    for (size_t i = 0; i < length; i++) {
        crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    }
    return (unsigned long)(crc ^ 0xFFFFFFFFu);
}

static uint32_t word(const unsigned char *p) {
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

unsigned char *skies_mod_patch_apply(const unsigned char *source, size_t source_length, const unsigned char *patch,
                                     size_t patch_length, size_t *result_length, const char **why) {
    uint32_t want_length, want_crc;
    unsigned char *out;
    size_t at = HEADER, written = 0;

    *result_length = 0;
    if (patch_length < HEADER || memcmp(patch, "SKPT", 4) != 0) {
        *why = "not a patch";
        return NULL;
    }
    if (word(patch + 4) != VERSION) {
        *why = "a patch of another version";
        return NULL;
    }
    if (word(patch + 8) != source_length || word(patch + 12) != skies_mod_patch_crc32(source, source_length)) {
        *why = "made for other bytes than the disc's (another region's disc or another file)";
        return NULL;
    }
    want_length = word(patch + 16);
    want_crc = word(patch + 20);
    out = malloc(want_length != 0 ? want_length : 1);
    if (out == NULL) {
        *why = "out of memory";
        return NULL;
    }
    for (;;) {
        unsigned step;
        uint32_t a, b;

        if (at >= patch_length) {
            *why = "the patch ends before its last step";
            break;
        }
        step = patch[at++];
        if (step == STEP_END) {
            if (written != want_length) {
                *why = "the patch builds a file of another length than it names";
                break;
            }
            if (skies_mod_patch_crc32(out, written) != want_crc) {
                *why = "the patch builds other bytes than it names";
                break;
            }
            *result_length = written;
            return out;
        }
        if (patch_length - at < 4 || (step == STEP_COPY && patch_length - at < 8)) {
            *why = "the patch ends inside a step";
            break;
        }
        if (step == STEP_COPY) {
            a = word(patch + at);
            b = word(patch + at + 4);
            at += 8;
            if (a > source_length || b > source_length - a) {
                *why = "a step copies past the end of the disc file";
                break;
            }
            if (b > want_length - written) {
                *why = "a step writes past the end of the file";
                break;
            }
            memcpy(out + written, source + a, b);
            written += b;
        } else if (step == STEP_ADD) {
            b = word(patch + at);
            at += 4;
            if (b > patch_length - at) {
                *why = "a step adds more bytes than the patch holds";
                break;
            }
            if (b > want_length - written) {
                *why = "a step writes past the end of the file";
                break;
            }
            memcpy(out + written, patch + at, b);
            at += b;
            written += b;
        } else {
            *why = "a step of an unknown kind";
            break;
        }
    }
    free(out);
    return NULL;
}
