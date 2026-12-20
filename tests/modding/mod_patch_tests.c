/*
 * A copy's patch (src/features/modfiles/mod_patch.c, docs/modding/files.md "A copy with a
 * patch"), on made-up files: nothing from a disc.
 */

#include "mod_patch.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(cond)                                                                    \
    do {                                                                               \
        if (!(cond)) {                                                                 \
            fprintf(stderr, "%s:%d: check failed: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                                \
        }                                                                              \
    } while (0)

typedef struct Out {
    unsigned char bytes[4096];
    size_t length;
} Out;

static void put8(Out *o, unsigned v) { o->bytes[o->length++] = (unsigned char)v; }

static void put32(Out *o, unsigned long v) {
    for (int k = 0; k < 4; k++) {
        put8(o, (unsigned)(v >> (8 * k)) & 0xFF);
    }
}

static void put_bytes(Out *o, const void *data, size_t n) {
    memcpy(o->bytes + o->length, data, n);
    o->length += n;
}

/* A patch's header for `source` and `result`. */
static void header(Out *o, const unsigned char *source, size_t source_length, const unsigned char *result,
                   size_t result_length) {
    put_bytes(o, "SKPT", 4);
    put32(o, 1);
    put32(o, (unsigned long)source_length);
    put32(o, skies_mod_patch_crc32(source, source_length));
    put32(o, (unsigned long)result_length);
    put32(o, skies_mod_patch_crc32(result, result_length));
}

static int refused(const unsigned char *source, size_t source_length, const Out *patch, const char *expect) {
    size_t length = 99;
    const char *why = NULL;
    unsigned char *out = skies_mod_patch_apply(source, source_length, patch->bytes, patch->length, &length, &why);
    int ok = out == NULL && length == 0 && why != NULL && (expect == NULL || strstr(why, expect) != NULL);
    if (!ok) {
        fprintf(stderr, "expected a refusal (%s), got %s\n", expect != NULL ? expect : "any", why != NULL ? why : "none");
    }
    free(out);
    return ok;
}

int main(void) {
    static const unsigned char source[] = "The disc's file: walls, floor, a door, and the texture archive.";
    static const unsigned char result[] = "The disc's file: NEW HALL, a door, and the texture archive. +more";
    const size_t sl = sizeof(source) - 1, rl = sizeof(result) - 1;
    /* result = source[0..17) + "NEW HALL" + source[29..end) + " +more" */
    const size_t keep_end = 17, cut_end = 29, tail = sizeof(source) - 1 - 29;
    Out p = {{0}, 0};
    unsigned char *out;
    size_t length = 0;
    const char *why = NULL;

    /* zlib's check value */
    CHECK(skies_mod_patch_crc32((const unsigned char *)"123456789", 9) == 0xCBF43926ul);
    CHECK(memcmp(result + 17, "NEW HALL", 8) == 0 && memcmp(result + 25, source + 29, tail) == 0);
    CHECK(rl == keep_end + 8 + tail + 6 && memcmp(result + 25 + tail, " +more", 6) == 0);

    header(&p, source, sl, result, rl);
    put8(&p, 1); put32(&p, 0); put32(&p, (unsigned long)keep_end);
    put8(&p, 2); put32(&p, 8); put_bytes(&p, "NEW HALL", 8);
    put8(&p, 1); put32(&p, (unsigned long)cut_end); put32(&p, (unsigned long)tail);
    put8(&p, 2); put32(&p, 6); put_bytes(&p, " +more", 6);
    put8(&p, 0);
    out = skies_mod_patch_apply(source, sl, p.bytes, p.length, &length, &why);
    CHECK(out != NULL && length == rl && memcmp(out, result, rl) == 0);
    free(out);

    /* Other bytes than the patch was made for: refused (another region's disc). */
    {
        unsigned char other[sizeof(source)];
        memcpy(other, source, sizeof(source));
        other[3] ^= 1;
        CHECK(refused(other, sl, &p, "other bytes"));
        CHECK(refused(source, sl - 1, &p, "other bytes"));
    }
    /* Cut short anywhere: refused. */
    for (size_t cut = 0; cut < p.length; cut++) {
        Out q = p;
        q.length = cut;
        CHECK(refused(source, sl, &q, NULL));
    }
    /* A copy past the disc file's end, an add past the patch's end, a step of no known
     * kind, the wrong result: refused. */
    {
        Out q = {{0}, 0};
        header(&q, source, sl, result, rl);
        put8(&q, 1); put32(&q, (unsigned long)sl - 4); put32(&q, 8);
        put8(&q, 0);
        CHECK(refused(source, sl, &q, "past the end of the disc file"));
    }
    {
        Out q = {{0}, 0};
        header(&q, source, sl, result, rl);
        put8(&q, 2); put32(&q, 4000); put_bytes(&q, "abc", 3);
        CHECK(refused(source, sl, &q, "more bytes than the patch holds"));
    }
    {
        Out q = {{0}, 0};
        header(&q, source, sl, result, rl);
        put8(&q, 7); put32(&q, 0); put32(&q, 0);
        CHECK(refused(source, sl, &q, "unknown kind"));
    }
    {
        Out q = {{0}, 0};
        header(&q, source, sl, result, rl);
        /* the source and two bytes more: the result's length, not its bytes */
        put8(&q, 1); put32(&q, 0); put32(&q, (unsigned long)sl);
        put8(&q, 2); put32(&q, (unsigned long)(rl - sl)); put_bytes(&q, "zz", rl - sl);
        put8(&q, 0);
        CHECK(refused(source, sl, &q, "other bytes than it names"));
    }
    {
        Out q = {{0}, 0};
        header(&q, source, sl, result, rl);
        put8(&q, 1); put32(&q, 0); put32(&q, 10);
        put8(&q, 0);
        CHECK(refused(source, sl, &q, "another length"));
    }
    {
        Out q = p;
        q.bytes[4] = 2; /* version */
        CHECK(refused(source, sl, &q, "another version"));
        q = p;
        q.bytes[0] = 'X';
        CHECK(refused(source, sl, &q, "not a patch"));
    }
    if (failures != 0) {
        fprintf(stderr, "%d mod patch checks failed\n", failures);
        return 1;
    }
    printf("mod patch tests passed\n");
    return 0;
}
