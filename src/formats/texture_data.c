/*
 * The texture system's disc data in host byte order (src/game/include/texture_data.h; plan
 * section 5.3, "Byte order of disc data"), and its host-side current-list slot.
 *
 * The texture archive
 * -------------------
 * Every model file (.mld) ends in a texture archive. The model loaders read the file
 * whole into one tracked-arena block (file_load_whole, aram_cache_read_back or the async loader),
 * register its entries through texture_cache_register_archive_texture from entry 0 upwards, shrink the block to
 * the end of the table (arena_resize_any_list) and relocate the model part (model_load_relocate_mld). The
 * table stays in the block; texture_cache_release_archive releases the textures by it later. As
 * texture_cache_register_archive_texture, the loaders and texture_cache_release_archive read it, with offsets from the file start:
 *
 *   +0x10 u32 table offset         texture_cache_register_archive_texture `offset_10`; model_load_with_textures and its three
 *                                  siblings `tableOffset_10`; texture_cache_release_archive `offset`
 *   table, at that offset:
 *     +0x0  u32 entry count        all of the above
 *     +0x4  entries, 0x2C bytes each:
 *       +0x00 char[0x20] name      compared and copied as bytes (string_compare_no_case,
 *                                  words_copy_block); left as it is
 *       +0x20 u32, +0x24 u32       the texture name record's first two words; the
 *                                  registration (render_texture_fill_name) writes them before any
 *                                  read, so they are left as they are
 *       +0x28 u32 size             texture_cache_register_archive_texture `size_28`: the image's byte length
 *   zero bytes, then the images in entry order, each `size` bytes (texture_cache_register_archive_texture skips
 *   the zeros and sums the earlier sizes). Each is a GVR image, below; texture_cache_register_gvr
 *   converts the ones it registers.
 *
 * The model header's other words (+0x0 record count, +0x4 records offset) belong to
 * the model relocation model_load_relocate_mld and are not touched here.
 *
 * The GVR image
 * -------------
 * Sega's Ninja texture file, GameCube flavour. render_texture_walk_to_header walks its chunks; it reads
 * each tag as a native word and byte-reverses it, so a GameCube file's tags are the
 * reversed cases there:
 *
 *   index chunk, "GCIX" (GameCube) or "GBIX" (Dreamcast):
 *     +0x0 tag                     bytes; see below
 *     +0x4 u32 payload length      read native and byte-reversed: the file stores it
 *                                  little-endian (8)
 *     +0x8 u32 global index        "GCIX": read native (big-endian in the file);
 *                                  "GBIX": byte-reversed (little-endian). It keys the
 *                                  texture cache (render_texture_bind_record_to_entry `owner`).
 *     payload of that length, then the next chunk
 *   texture header, "GVRT" (GameCube) or "PVRT" (Dreamcast), 0x10 bytes:
 *     +0x0 tag
 *     +0x4 u32 data length         never read; left as it is
 *     +0x8 u32 format word         render_texture_walk_to_header Header.format (PVRT byte-reversed);
 *                                  texture_cache_register_gvr `field_08`. Bits 0-7 the GX format,
 *                                  bits 8-15 the Ninja flags render_texture_format_and_size decodes.
 *     +0xC u16 width, +0xE u16 height
 *     +0x10 texels (and palette)   a GX payload, copied into the cache's image
 *                                  (render_texture_copy_texels_to_slot); stays big-endian for aurora
 *
 * Each numeric field is converted so that the host's native load gives what the
 * console's native load gives: a big-endian field becomes host order, and a field the
 * file stores little-endian (which the game byte-reverses after loading) is swapped
 * too, so the game's own reversal still yields its value. Tags stay as bytes, since
 * texture_cache_register_archive_texture, texture_cache_register_list and texture_cache_register_gvr compare them byte by byte; the overrides
 * that read them as words read them big-endian (skies_texture_load_be32).
 *
 * Swapping twice would undo the conversion, and the tags do not change, so each
 * conversion is recorded (block and converted words) as musyx_data.c does; a call for
 * a recorded block whose words still match is skipped. A new file read into the same
 * block is big-endian there, which differs unless every one of those words is a byte
 * palindrome.
 */

#include "../features/savestate/save_state.h"
#include "platform.h"
#include "../game/include/texture_data.h"

#include <stdint.h>
#include <string.h>

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "texture_data.c converts big-endian disc data for a little-endian host"
#endif

#define MODULE "skies::texture"

#define ENTRY_SIZE 0x2Cu
#define MODEL_HEADER_SIZE 0x14u /* the table offset is the last word read */
#define TEXTURE_HEADER_SIZE 0x10u
#define MAX_INDEX_LENGTH 0x100u /* "GCIX" carries 8; anything far larger is not one */
#define MAX_CHUNKS 4

void *skies_texture_list;

static uint16_t swap16(uint16_t value) { return (uint16_t)(value >> 8 | value << 8); }

static uint32_t swap32(uint32_t value) {
    return value >> 24 | (value >> 8 & 0xFF00u) | (value << 8 & 0xFF0000u) | value << 24;
}

static uint32_t load32(const uint8_t *p) {
    uint32_t value;
    memcpy(&value, p, sizeof(value));
    return value;
}

static void convert32(uint8_t *p) {
    uint32_t value = swap32(load32(p));
    memcpy(p, &value, sizeof(value));
}

static void convert16(uint8_t *p) {
    uint16_t value;
    memcpy(&value, p, sizeof(value));
    value = swap16(value);
    memcpy(p, &value, sizeof(value));
}

unsigned int skies_texture_load_be32(const void *p) { return swap32(load32(p)); }

static int tag_is(const uint8_t *p, const char *tag) { return memcmp(p, tag, 4) == 0; }

/* --------------------------------------------------------------------------- */
/* Conversions already made */

#define RECORDS 32

typedef struct Converted {
    const void *block;
    uint32_t words[3];
} Converted;

typedef struct Ledger {
    Converted records[RECORDS];
    unsigned next;
} Ledger;

static int ledger_has(const Ledger *ledger, const void *block, const uint32_t words[3]) {
    unsigned i;
    for (i = 0; i < RECORDS; i++) {
        if (ledger->records[i].block == block && memcmp(ledger->records[i].words, words, sizeof(uint32_t) * 3) == 0) {
            return 1;
        }
    }
    return 0;
}

static Ledger archives;
static Ledger images;

static void ledger_add(Ledger *ledger, const void *block, const uint32_t words[3]) {
    unsigned i;
    Converted *record = NULL;

    for (i = 0; i < RECORDS; i++) {
        if (ledger->records[i].block == block) {
            record = &ledger->records[i];
        }
    }
    if (record == NULL) {
        record = &ledger->records[ledger->next];
        ledger->next = (ledger->next + 1) % RECORDS;
    }
    record->block = block;
    memcpy(record->words, words, sizeof(uint32_t) * 3);
}

/* --------------------------------------------------------------------------- */
/* The texture archive */

static SKIES_NORETURN void malformed(const void *archive, const char *what, uint32_t offset, uint32_t value) {
    skies_log(SKIES_LOG_FATAL, MODULE, "texture archive %p: %s at +0x%X (0x%X); its textures cannot be registered",
              archive, what, offset, value);
    skies_exit(1);
}

/* The archive's table offset, count and first entry size, read natively through the
 * table offset `table`, which the caller has checked. */
static void archive_words(const uint8_t *file, uint32_t table, uint32_t words[3]) {
    words[0] = load32(file + 0x10);
    words[1] = load32(file + table);
    words[2] = words[1] != 0 ? load32(file + table + 4 + 0x28) : 0;
}

/* Whether `file` is an archive this file converted and nothing has rewritten since.
 * The table is only read through the recorded (converted, checked) offset. */
static int archive_converted(const uint8_t *file) {
    unsigned i;
    for (i = 0; i < RECORDS; i++) {
        const Converted *record = &archives.records[i];
        uint32_t words[3];

        if (record->block != file || load32(file + 0x10) != record->words[0]) {
            continue;
        }
        archive_words(file, record->words[0], words);
        if (memcmp(words, record->words, sizeof(words)) == 0) {
            return 1;
        }
    }
    return 0;
}

void skies_texture_archive_to_host(void *archive, unsigned int length) {
    uint8_t *file = archive;
    uint32_t table;
    uint32_t count;
    uint32_t i;
    uint32_t words[3];
    uint64_t end;

    if (file == NULL) {
        skies_log(SKIES_LOG_FATAL, MODULE, "texture archive is null");
        skies_exit(1);
    }
    if (length != 0 && length < MODEL_HEADER_SIZE) {
        malformed(archive, "file shorter than its header", 0, length);
    }
    if (archive_converted(file)) {
        skies_log(SKIES_LOG_DEBUG, MODULE, "texture archive %p is already in host order", archive);
        return;
    }

    /* Check the table before converting anything. */
    table = swap32(load32(file + 0x10));
    if ((table & 3) != 0 || table < MODEL_HEADER_SIZE || (length != 0 && (uint64_t)table + 4 > length)) {
        malformed(archive, "texture table offset", 0x10, table);
    }
    count = swap32(load32(file + table));
    end = (uint64_t)table + 4 + (uint64_t)count * ENTRY_SIZE;
    if (count > 0x10000 || (length != 0 && end > length)) {
        malformed(archive, "texture table outside the file", table, count);
    }
    if (length != 0) {
        uint64_t images = 0;
        for (i = 0; i < count; i++) {
            images += swap32(load32(file + table + 4 + i * ENTRY_SIZE + 0x28));
        }
        if (end + images > length) {
            malformed(archive, "texture images outside the file", table, (uint32_t)images);
        }
    }

    /* Convert: each entry's size, the count, the table offset. */
    for (i = 0; i < count; i++) {
        convert32(file + table + 4 + i * ENTRY_SIZE + 0x28);
    }
    convert32(file + table);
    convert32(file + 0x10);

    archive_words(file, table, words);
    ledger_add(&archives, archive, words);
    skies_log(SKIES_LOG_DEBUG, MODULE, "texture archive %p: %u entries in host order", archive, count);
}

/* --------------------------------------------------------------------------- */
/* The GVR image */

/* The image's index id, format word and size word as they read now; zero for a
 * missing index chunk. `header` is the texture header, `index` the last index chunk
 * or null. */
static void image_words(const uint8_t *index, const uint8_t *header, uint32_t words[3]) {
    words[0] = index != NULL ? load32(index + 8) : 0;
    words[1] = load32(header + 8);
    words[2] = load32(header + 0xC);
}

/* Walks the chunks from `image` as render_texture_walk_to_header does, without changing anything:
 * returns the texture header and sets *index to the last index chunk (or null). The
 * lengths are read as the file stores them (little-endian) or, once converted, as
 * the host reads them; `converted` says which. */
static uint8_t *find_header(uint8_t *image, int converted, uint8_t **index) {
    uint8_t *chunk = image;
    int i;

    *index = NULL;
    for (i = 0; i < MAX_CHUNKS; i++) {
        if (tag_is(chunk, "GVRT") || tag_is(chunk, "PVRT")) {
            return chunk;
        }
        if (tag_is(chunk, "GCIX") || tag_is(chunk, "GBIX")) {
            /* The file stores the length little-endian, which is the host's order;
             * a converted chunk holds it swapped. */
            uint32_t length = load32(chunk + 4);
            if (converted) {
                length = swap32(length);
            }
            if (length > MAX_INDEX_LENGTH || (length & 3) != 0) {
                return NULL;
            }
            *index = chunk;
            chunk += 8 + length;
            continue;
        }
        return NULL;
    }
    return NULL;
}

void skies_texture_image_to_host(void *image) {
    uint8_t *index;
    uint8_t *header;
    uint8_t *chunk;
    uint32_t words[3];
    int i;

    if (image == NULL) {
        return;
    }

    header = find_header(image, 1, &index);
    if (header != NULL) {
        image_words(index, header, words);
        if (ledger_has(&images, image, words)) {
            skies_log(SKIES_LOG_DEBUG, MODULE, "texture image %p is already in host order", image);
            return;
        }
    }

    header = find_header(image, 0, &index);
    if (header == NULL) {
        skies_log(SKIES_LOG_ERROR, MODULE,
                  "texture image %p: no texture header after its index chunks (first tag %02X %02X %02X %02X); "
                  "not converted",
                  image, ((uint8_t *)image)[0], ((uint8_t *)image)[1], ((uint8_t *)image)[2], ((uint8_t *)image)[3]);
        return;
    }

    /* Each index chunk's length and id, then the header's format, width and height. */
    chunk = image;
    for (i = 0; i < MAX_CHUNKS && chunk != header; i++) {
        uint32_t length = load32(chunk + 4); /* little-endian in the file */
        convert32(chunk + 4);
        if (length >= 4) {
            convert32(chunk + 8); /* the global index, the payload's first word */
        }
        chunk += 8 + length;
    }
    convert32(header + 8);
    convert16(header + 0xC);
    convert16(header + 0xE);

    image_words(index, header, words);
    ledger_add(&images, image, words);
}

/* Save states (src/features/savestate): the blocks already converted. */
void skies_state_texture_data(SkiesState *state) {
    SKIES_STATE_VALUE(state, archives);
    SKIES_STATE_VALUE(state, images);
}
