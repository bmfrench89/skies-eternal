/*
 * The game's font file FontData.US in host byte order (src/game/include/font_data.h; plan
 * section 5.3, "Byte order of disc data").
 *
 * The font loader reads the file whole into the heap block font_file (font_loader_open,
 * 0x13020 bytes, the size text_setup_console_font allocates). When the read completes,
 * font_loader_step_finish calls the relocation font_relocate, which this file serves: it converts
 * the tables in place, once, and the relocation then turns their offsets into guest
 * addresses (decision 0008). The disc holds the file big-endian.
 *
 * The file, as font_relocate (relocation) and text_find_glyph (glyph lookup) read it. Every
 * offset counts from the start of the file:
 *
 *   header, +0x00:
 *     +0x0 u8[4] magic "AFNT"   compared byte by byte against font_file_magic
 *     +0x4 u32                  never read; left as it is
 *     +0x8 u32 tables offset    text_find_glyph `tables_08`
 *     +0xC u32 table count      font_relocate `entry_count`
 *   table, 8 bytes each (text_find_glyph indexes 0, 1 and the range table's table_04):
 *     +0x0 u32 glyphs offset    `glyphs_00`
 *     +0x4 u32 glyph count      the relocation's inner loop bound
 *   glyph, 8 bytes each:
 *     +0x0 u16 run-length flag  text_find_glyph `packed_00`, tested against zero
 *     +0x2 u16                  never read; left as it is
 *     +0x4 u32 bitmap offset    `bitmap_04`
 *   bitmap: a 24x24 I4 texture (0x120 bytes) that text_draw_queued_character copies into its glyph
 *     ring for GXInitTexObj (format 0), or, when the flag is set, (value, count) byte
 *     pairs that text_expand_glyph expands to those 0x120 bytes. Both are byte data the GPU
 *     or a byte loop reads, so they stay as they are.
 *
 * The file is checked before anything changes: tables and glyph records must lie
 * inside the block, on 4-byte boundaries, without overlapping each other (retail's
 * relocation would add the base twice to a shared record), and every bitmap must start
 * inside the block (a plain one must fit in it). Anything else cannot be relocated
 * into guest addresses, so it stops the game.
 */

#include "platform.h"
#include "../game/include/font_data.h"

#include "disc_layout.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "font_data.c converts a big-endian font for a little-endian host"
#endif

#define MODULE "skies::font"

#define HEADER_SIZE 0x10u
#define RECORD_SIZE 8u
#define BITMAP_SIZE 0x120u /* 24x24 I4 */

typedef struct Font {
    uint8_t *data;
    uint32_t length;
    uint8_t *used; /* one per 4-byte word: claimed by a table or glyph record */
} Font;

static SKIES_NORETURN void malformed(const char *what, uint32_t offset, uint32_t value) {
    skies_log(SKIES_LOG_FATAL, MODULE, "FontData.US: %s at +0x%X (0x%X); the text system cannot relocate it",
              what, offset, value);
    skies_exit(1);
}

static uint16_t swap16(uint16_t value) { return (uint16_t)(value >> 8 | value << 8); }

static uint32_t swap32(uint32_t value) {
    return value >> 24 | (value >> 8 & 0xFF00u) | (value << 8 & 0xFF0000u) | value << 24;
}

/* The big-endian u32 at `offset`, which the caller has checked. */
static uint32_t load_be32(const Font *font, uint32_t offset) {
    uint32_t value;
    memcpy(&value, font->data + offset, sizeof(value));
    return swap32(value);
}

static uint16_t load_be16(const Font *font, uint32_t offset) {
    uint16_t value;
    memcpy(&value, font->data + offset, sizeof(value));
    return swap16(value);
}

/* The layout: the header's magic and unread word stay bytes, its table offset and
 * count are words; each table record is the glyph table's offset and count; each
 * glyph is its run-length flag, an unread halfword and its bitmap's offset. */
static const SkiesLayoutTable glyph_layout[] = {
    {"glyph table", "h2bw", SKIES_LAYOUT_WORD, 0, SKIES_LAYOUT_WORD, 4, RECORD_SIZE, NULL, 0},
};
static const SkiesLayoutTable table_layout[] = {
    {"table list", "2w", SKIES_LAYOUT_WORD, 0x8, SKIES_LAYOUT_WORD, 0xC, RECORD_SIZE, glyph_layout, 1},
};
static const SkiesLayoutTable font_layout[] = {
    {"header", "8b2w", SKIES_LAYOUT_CONSTANT, 0, SKIES_LAYOUT_CONSTANT, 1, 0, table_layout, 1},
};

/* Claims `count` 8-byte records at `offset`: inside the file, aligned, not claimed
 * before. `what` names them in the message. */
static void claim(Font *font, const char *what, uint32_t offset, uint32_t count) {
    uint64_t end = (uint64_t)offset + (uint64_t)count * RECORD_SIZE;
    uint32_t word;

    if ((offset & 3) != 0) {
        malformed(what, offset, count);
    }
    if (end > font->length) {
        malformed(what, offset, count);
    }
    for (word = offset / 4; word < (uint32_t)(end / 4); word++) {
        if (font->used[word]) {
            malformed(what, offset, count);
        }
        font->used[word] = 1;
    }
}

void skies_font_data_to_host(void *file, unsigned int length) {
    Font font;
    uint32_t tables;
    uint32_t table_count;
    uint32_t i;
    uint32_t j;

    if (file == NULL || length < HEADER_SIZE) {
        skies_log(SKIES_LOG_FATAL, MODULE, "FontData.US: block %p of 0x%X bytes is too short", file, length);
        skies_exit(1);
    }
    font.data = file;
    font.length = length;
    if (memcmp(font.data, "AFNT", 4) != 0) {
        malformed("no AFNT magic", 0, load_be32(&font, 0));
    }
    font.used = calloc(length / 4 + 1, 1);
    if (font.used == NULL) {
        skies_log(SKIES_LOG_FATAL, MODULE, "no memory to convert FontData.US");
        skies_exit(1);
    }
    memset(font.used, 1, HEADER_SIZE / 4); /* the header */

    /* Check every table, glyph record and bitmap start before converting anything. */
    tables = load_be32(&font, 0x8);
    table_count = load_be32(&font, 0xC);
    claim(&font, "table list", tables, table_count);
    for (i = 0; i < table_count; i++) {
        uint32_t table = tables + i * RECORD_SIZE;
        uint32_t glyphs = load_be32(&font, table);
        uint32_t glyph_count = load_be32(&font, table + 4);

        claim(&font, "glyph table", glyphs, glyph_count);
        for (j = 0; j < glyph_count; j++) {
            uint32_t glyph = glyphs + j * RECORD_SIZE;
            uint32_t bitmap = load_be32(&font, glyph + 4);
            uint32_t extent = load_be16(&font, glyph) != 0 ? 2 : BITMAP_SIZE;

            if (bitmap > length || extent > length - bitmap) {
                malformed("glyph bitmap outside the file", glyph, bitmap);
            }
        }
    }

    /* Convert, by the layout above (src/host/disc_layout.h). */
    if (!skies_layout_apply(font.data, length, font_layout, sizeof(font_layout) / sizeof(font_layout[0]), NULL)) {
        malformed("a table outside the file", 0x8, tables);
    }
    free(font.used);
    skies_log(SKIES_LOG_DEBUG, MODULE, "FontData.US: %u glyph tables in host order", table_count);
}
