/*
 * text: the text queue and the font.
 *
 * Text is not drawn where it is asked for. A caller queues a record (the characters and
 * a copy of the current style: colour, position, depth, scale), and once a frame
 * text_draw_queued_records draws every queued record and frees it. Each character is drawn as one
 * textured quad from a 24x24 glyph: from the game's own font file FontData.US once it
 * is loaded, and before that from the console's built-in font.
 *
 * The functions are in retail address order (0x801E1F3C to 0x801E3718) and still carry
 * their address names. A comment that begins "Override for" says what the port changed
 * from the decomp's source.
 */

#include "guest.h"
#include <stdarg.h>
#include <stdio.h>
#include "font_data.h"
#include "text.h"

typedef float f32;
typedef int s32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed short s16;
typedef signed char s8;

/* One 24x24 I4 glyph texture: a slot of the glyph ring. */
typedef struct TextGlyph {
    char data[0x120];
} TextGlyph;

/* A corner of a character's quad: position and texture coordinate. */
typedef struct TextVertex {
    f32 x;
    f32 y;
    f32 s;
    f32 t;
} TextVertex;

typedef struct TextQuad {
    TextVertex first;
    TextVertex second;
    TextVertex third;
    TextVertex fourth;
} TextQuad;

typedef struct TextColor {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} TextColor;

/*
 * FontData.US ("AFNT") as loaded: a header, tables, and in each table glyph records.
 * Its offsets become 4-byte guest addresses when font_relocate relocates it.
 */
typedef struct FontFile {
    u8 magic[4];
    u32 pad_04;
    GuestPtr tables_08;
    u32 table_count_0C;
} FontFile;

typedef struct FontTable {
    GuestPtr glyphs_00;
    u32 count_04;
} FontTable;

typedef struct FontGlyph {
    u16 packed_00;        /* nonzero: the bitmap is run-length coded */
    u16 pad_02;
    GuestPtr bitmap_04;
} FontGlyph;

/* Character codes low..high are glyphs base.. of a table. */
typedef struct FontRange {
    u16 low_00;
    u16 high_02;
    u16 table_04;
    u16 base_06;
} FontRange;

/* One character code outside the ranges, and its glyph in table 1. */
typedef struct FontSpecial {
    u16 code_00;
    u16 index_02;
} FontSpecial;

_Static_assert(sizeof(FontFile) == 0x10, "font header is 0x10 bytes");
_Static_assert(sizeof(FontTable) == 0x8, "font table record is 8 bytes");
_Static_assert(sizeof(FontGlyph) == 0x8, "font glyph record is 8 bytes");

typedef void (*FontLoaderStep)(void);

/* font_loader_open's read length, the size of the block text_setup_console_font allocates. */
#define FONT_DATA_US_SIZE 0x13020
/* skies: language. The Japanese executable's font_loader_open (0x801E3574) reads 0xE3860
 * bytes of FontData.JP, and its text_setup_console_font (0x801E35EC) allocates that much
 * (decision 0048). */
#define FONT_DATA_JP_SIZE 0xE3860
#define FONT_DATA_SIZE (skies_language_japanese() ? FONT_DATA_JP_SIZE : FONT_DATA_US_SIZE)

/* The current style, and the stack of up to eight colours text_colour_stack_push pushes it on. */
extern TextStyle text_style;
extern u32 colour_stack[];
extern s32 text_colour_depth;              /* colours on the stack */
/* The queue: its head, tail and count. */
extern TextRecord *text_queue_head;
extern TextRecord *text_queue_tail;
extern s32 text_queue_count;
/* While the queue is drawn: the last colour taken (0xAARRGGBB) and its 0xRRGGBBAA form,
 * the pen (x, y) and the x a new line returns to. */
extern u32 text_last_record_colour;
extern u32 text_tev_colour1;
extern f32 text_pen_x;
extern f32 text_pen_y;
extern f32 text_pen_line_start_x;
extern u32 text_tev_colour2;              /* the second TEV colour, 0xRRGGBBAA */
/* The glyph ring: 512 glyph textures, the next slot, the texture object and the quad. */
extern TextGlyph *glyph_ring;
extern s32 text_glyph_ring_slot;
extern char text_glyph_texture_object[];
extern TextVertex text_character_quad[];
/* The heaps: text records, FontData.US and the glyph ring; the console font. */
extern s32 text_heap;
extern s32 main_heap;
/* The console's built-in font and its encoding (1: Shift-JIS). */
extern void *console_font;
extern u16 console_font_encoding;
/* FontData.US: the loaded file, its loader's state (3: loaded) and steps, its DVD file
 * block and path, and the tables that place character codes in it. */
extern FontFile *font_file;
extern s32 font_loader_state;
extern FontLoaderStep font_loader_steps[];
extern char font_file_info[];
extern char font_file_path[];
extern FontRange font_glyph_ranges[];
extern FontSpecial font_special_glyphs[];
extern u32 font_file_magic;              /* "AFNT" */
extern s32 screen_height_pixels;
extern s32 screen_width_pixels;

extern void *heap_allocate_zeroed(s32 heap, u32 size);
extern void heap_free(s32 heap, void *allocation);
extern void disc_change_to_saved_directory(void);
extern f32 screen_depth_map_range(f32 value);
extern void fn_80232E94(void *address, u32 count);
extern u16 fn_80234E58(void);
extern void fn_80234F3C(void *arg0, void *arg1);
extern void fn_80235270(u8 *code, TextGlyph *destination, s32 arg2, s32 arg3, s32 *width);
extern s32 fn_8023A818(void *arg0, void *arg1);
extern void fn_8023A8E0(void *arg0);
extern void fn_8023AB88(void *arg0, void *arg1, s32 arg2, s32 arg3, void (*arg4)(void), s32 arg5);
extern void fn_8024CD94(s32 arg0, s32 arg1);
extern void fn_8024D25C(void);
extern void fn_8024D294(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
extern void fn_8024DA9C(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
extern void fn_8024DD6C(s32 arg0);
extern void fn_8024E478(int arg0, int format, u16 count);
extern void fn_8024FA9C(s32 arg0);
extern void fn_8024FAE0(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
extern void fn_8024FDD0(void *object, void *image, u16 width, u16 height, s32 format, s32 wrap_s, s32 wrap_t,
                        u8 mipmap);
extern void fn_802504A4(void *object, s32 texture_map);
extern void fn_80250F74(s32 arg0);
extern void fn_80251138(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
extern void fn_8025117C(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
extern void fn_802511C0(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
extern void fn_80251228(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5);
extern void fn_80251290(s32 arg0, TextColor value);
extern void fn_802513DC(s32 arg0, s32 arg1, s32 arg2);
extern void fn_802515A0(s32 arg0, s32 arg1, s32 arg2, s32 arg3);
extern void fn_80251778(s32 arg0);
extern void render_set_blend_side(s32 side, s32 kind);
extern void render_forget_loaded_state(void);
extern void view_load_screen_projection(void);
extern void *memcpy(void *destination, const void *source, u32 count);

/*
 * skies: language (decision 0046, src/features/language). The European disc's text is
 * Windows-1252, one byte a character (accents, the name brackets 0xAB and 0xBB, 0x85 for an
 * ellipsis), where the US text is ASCII with two-byte Shift-JIS codes whose lead bytes
 * 0x81..0x98 overlap it. With a European language each decoder below reads every byte as
 * one character; with English, the US decoding is unchanged.
 */
extern int skies_language_text_encoding(void);
/* skies: language (decision 0058). The glyph of a letter the font lacks, for a language mod. */
extern int skies_language_glyph(int code, unsigned char *glyph);
static inline int single_byte_text(void) { return skies_language_text_encoding() != 0; }
/* skies: language (decision 0058). A string of the executable whose translation did not fit its
 * place is drawn from where it went, whichever code draws it. */
extern const char *skies_language_string(const char *us);
extern int skies_language_fan_text(void);
/* skies: language. Japanese (decision 0048) keeps the US two-byte decoding and draws its
 * kanji from FontData.jp: see text_draw_queued_record, text_find_glyph, font_loader_open and
 * text_setup_console_font. */
extern int skies_language_japanese(void);
extern void *memset(void *destination, int value, u32 count);
extern u32 strlen(const char *string);
extern int strcmp(const char *a, const char *b);

void text_draw_queued_character(s32 code, const TextPen *input, f32 *width_out, f32 *height_out);
void text_draw_queued_record(TextRecord *node);
void text_place_character_quad(s32 mode, s32 glyph, const TextPen *input, TextQuad *quad, f32 *width, f32 *height,
                 f32 glyph_width, f32 glyph_height);
void text_expand_glyph(u8 *dst, const u8 *src);
void *text_find_glyph(int code_wide, s32 *packed);
TextRecord *text_allocate_record(u8 *text, int limit_wide);
TextRecord *text_allocate_record_for_string(u8 *text);
void font_relocate(FontFile *header);
void font_read_callback(void);

/* --- 0x801E1F3C: draw and free the queued text records --- */

/*
 * Override for src/matching/fn_801E1F3C.c (draw and free the queued text records):
 * the record keeps its retail layout, so its next link at +0x2C is a 4-byte guest
 * address (guest.h); a host pointer would sit at +0x30, over the record's character
 * count. The heap index text_heap is a 4-byte int, not a pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 */

/*
 * text_draw_queued_records: the text task's pass.
 * Game: draws all text queued this frame: window text, labels, numbers.
 * In: the queue (text_queue_head, count text_queue_count).
 * Out: nothing.
 * Side effects: draws every queued text record (text_draw_queued_record), frees each node to heap
 *   text_heap and empties the queue; restores the default template depth. With
 *   --widescreen, each record is drawn under the edge pin its drawer had when it was
 *   queued (skies_widescreen_text_draw; port only, off by default).
 * Confirmed: read from code; the queue is drawn once a frame, after the drawers (the
 *   --trace-2d-callers stacks of window text end here, docs/widescreen.md).
 */
extern void skies_widescreen_text_queued(const void *record);
extern void skies_widescreen_text_draw(const void *record);

void text_draw_queued_records(void) {
    s32 count;
    TextRecord* current;
    TextRecord* node;

    if (text_queue_count != 0) {
        f32 zero = 0.0f;

        count = text_queue_count;
        node = text_queue_head;
        /* Reset the pen position (x, y) and line-start x. */
        text_pen_x = zero;
        text_pen_y = zero;
        text_pen_line_start_x = zero;

        /* Blend presets 8/6 = source alpha / inverse source alpha. */
        render_set_blend_side(0, 8);
        render_set_blend_side(1, 6);
        view_load_screen_projection();
        /* Vertex format 7: direct f32 position (9) and texture 0 (13). */
        fn_8024D25C();
        fn_8024CD94(9, 1);
        fn_8024CD94(13, 1);
        fn_8024D294(7, 9, 1, 4, 0);
        fn_8024D294(7, 13, 1, 4, 0);

        do {
            current = node;

            skies_widescreen_text_draw(current); /* skies: the pin it was queued under */
            text_draw_queued_record(current);
            node = HOST(current->next_2C);
            heap_free(text_heap, current);
            count--;
        } while (count > 0);
        skies_widescreen_text_draw(0); /* skies: unpin, forget the records' pins */

        render_forget_loaded_state();
        text_queue_count = 0;
        /* Template depth back to its default (-1.07f). */
        text_style.pen_04.depth = -1.0699999f;
    }
}

/* --- 0x801E203C: draw one character of queued text --- */

/*
 * Override for src/matching/fn_801E203C.c (draw one character of queued text): three
 * byte-order and ABI fixes for a little-endian host. The two-byte character code for
 * OSGetFontTexel is stored lead byte first, as retail's big-endian halfword store
 * leaves it. The two TEV colours go to GXSetTevColor (fn_80251290) as a GXColor by
 * value, built from the 0xRRGGBBAA words text_tev_colour1 (text_draw_queued_record) and text_tev_colour2
 * (retail data, in host order in the image): retail passes the address of a copy,
 * the PPC EABI form of a small struct argument, which the host bridge would read as
 * the colour. The write-gather pipe stores call skies_fifo_f32, as the `wgpipe`
 * transform does for decomp units.
 * Port rule: preserve retail ABI and data assumptions;
 * "GX FIFO render boundaries".
 *
 * Once FontData.US is loaded (font_loader_state >= 3) the glyph comes from the font
 * (text_find_glyph), expanded by text_expand_glyph when run-length coded; before that the IPL
 * font renders it (OSGetFontTexel). The 24x24 I4 glyph goes into the next slot of the
 * 512-slot ring glyph_ring, is bound as texture map 7 and drawn as a textured quad
 * with the node's colours.
 */

static inline void write_position(f32 x, f32 y, f32 z) {
    skies_fifo_f32(x);
    skies_fifo_f32(y);
    skies_fifo_f32(z);
}

static inline void write_uv(f32 s, f32 t) {
    skies_fifo_f32(s);
    skies_fifo_f32(t);
}

/*
 * glyph_ring_wait: waits for aurora when the next glyph slot may still be unread (port only).
 *
 * Game: none. The console's GPU draws a character moments after the CPU writes it, so retail
 *   reuses the 512 slots freely. Aurora reads textures later, at the frame's end by default
 *   (src/sdk/gx_draw.c), and a frame may draw more characters than there are slots: the item
 *   menu draws 615, and its party names came out as letters of the text drawn after them.
 * In: glyph_slots_filled, the slots written since the drain glyph_slots_drain.
 * Out: nothing.
 * Side effects: when all the slots were written since aurora's last drain, drains it
 *   (skies_gx_drain_for_reuse). The text queue is drawn after everything else in the frame
 *   (text_draw_queued_records), so the arrays the frame rewrites are in their last state.
 * Confirmed: glyphs counted per frame in the replay session fr-menus and in the same menus in
 *   English (2026-12-15); both match main's pictures with it, and not without it
 *   (the development notes, "A ring the game reuses within a frame").
 */
#define GLYPH_SLOTS 512
extern unsigned int skies_gx_drains(void);    /* src/sdk/gx_objects.c */
extern void skies_gx_drain_for_reuse(void);   /* src/sdk/gx_sync.cpp */
static u32 glyph_slots_filled;
static u32 glyph_slots_drain;

static void glyph_ring_wait(void) {
    if (glyph_slots_drain != skies_gx_drains()) {
        glyph_slots_filled = 0;
    } else if (glyph_slots_filled >= GLYPH_SLOTS) {
        skies_gx_drain_for_reuse();
        glyph_slots_filled = 0;
    }
    glyph_slots_drain = skies_gx_drains();
}

/* A 0xRRGGBBAA word as the GXColor whose bytes the console stores it as. */
static inline TextColor rgba(u32 value) {
    TextColor color;

    color.r = (u8)(value >> 24);
    color.g = (u8)(value >> 16);
    color.b = (u8)(value >> 8);
    color.a = (u8)value;
    return color;
}

/*
 * text_draw_queued_character: draws one character of queued text.
 *
 * Game: every glyph of on-screen text: from FontData.US once it is loaded (font_loader_state >=
 *   3), before that from the console's IPL font (OSGetFontTexel), which the port reads from
 *   the user's font_western.bin or, without one, its built-in stand-in (assets/font).
 * In: the character code (two bytes for a double-byte code); the text node (position, the
 *   colours text_tev_colour1 and text_tev_colour2 as 0xRRGGBBAA words); two float pointers.
 * Out: nothing.
 * Side effects: renders the 24x24 I4 glyph (text_find_glyph, expanded by text_expand_glyph when
 *   run-length coded) into the next of the 512 slots of glyph_ring; binds it as texture map 7;
 *   sets the two TEV colours and writes a textured quad to the FIFO. Port only: waits for
 *   aurora before it reuses a slot of the same frame (glyph_ring_wait).
 * Confirmed: read from code (the development notes, the font plan); the boot screens and
 *   title it draws for play as in Dolphin, compared frame by frame
 *   (the development notes). Control bytes such as 0x01 get no glyph
 *   (the development notes, "A text control byte gets no glyph").
 */
void text_draw_queued_character(s32 code, const TextPen *input, f32 *width_out, f32 *height_out) {
    f32 z;
    TextVertex *vertices;
    TextGlyph *destination;
    s32 fallback;

    z = screen_depth_map_range(input->depth);
    glyph_ring_wait(); /* skies */
    destination = glyph_ring + text_glyph_ring_slot;

    if (skies_language_glyph((u16)code, (u8 *)destination)) { /* skies: language */
        text_place_character_quad(0, code, input, (TextQuad *)text_character_quad, width_out, height_out, 24.0f, 24.0f);
    } else if (font_loader_state >= 3) {
        f32 one = 24.0f;

        text_place_character_quad(0, code, input, (TextQuad *)text_character_quad, width_out, height_out, one, one);
        {
            TextGlyph *glyph = text_find_glyph(code, &fallback);

            if (glyph == 0) {
                return;
            }
            if (fallback != 0) {
                text_expand_glyph((u8 *)destination, (const u8 *)glyph);
            } else {
                memcpy(destination, glyph, 0x120);
            }
        }
    } else {
        u16 glyph_code;
        u8 code_buffer[3];
        s32 width;
        f32 glyph_width;

        if (((u32)code & 0xFFFF) < 0x80 || single_byte_text()) { /* skies: language, EU 0x801E3D18 */
            code_buffer[0] = (u8)code;
            code_buffer[1] = 0;
        } else {
            glyph_code = (u16)code;
            /* Retail's halfword store: lead byte first. */
            code_buffer[0] = (u8)(glyph_code >> 8);
            code_buffer[1] = (u8)glyph_code;
        }
        code_buffer[2] = 0;

        memset(destination, 0, 0x120);
        fn_80235270(code_buffer, destination, 0, 6, &width);
        glyph_width = (f32)width;
        text_place_character_quad(1, code, input, (TextQuad *)text_character_quad, width_out, height_out, glyph_width, 24.0f);
    }

    fn_8024FDD0(text_glyph_texture_object, destination, 0x18, 0x18, 0, 0, 0, 0);
    fn_802504A4(text_glyph_texture_object, 7);
    fn_80232E94(destination, 0x120);
    fn_8024FA9C(0);
    fn_8024DD6C(1);
    fn_80251778(1);
    fn_80250F74(0);
    fn_8024DA9C(0, 1, 4, 0x3C, 0, 0x7D);
    fn_802515A0(0, 0, 7, 0xFF);
    fn_802513DC(0, 0, 0);
    fn_80251138(0, 0xF, 2, 8, 4);
    fn_802511C0(0, 0, 0, 0, 1, 0);
    fn_8025117C(0, 7, 1, 4, 2);
    fn_80251228(0, 0, 0, 0, 1, 0);
    fn_8024FAE0(4, 0, 0, 0, 0, 2, 2);
    {
        u32 color0;
        u32 color1;

        color0 = text_tev_colour1;
        fn_80251290(1, rgba(color0));
        color1 = text_tev_colour2;
        fn_80251290(2, rgba(color1));
    }
    vertices = text_character_quad;
    fn_8024E478(0x80, 7, 4);

    {
        f32 cursor;

        for (cursor = 0.0f; cursor < 4.0f; cursor += 1.0f) {
            write_position(vertices->x, vertices->y, z);
            write_uv(vertices->s, vertices->t);
            vertices++;
        }
    }

    glyph_slots_filled++; /* skies */
    text_glyph_ring_slot++;
    text_glyph_ring_slot &= 0x1FF;
}

/* --- 0x801E236C: draw one queued text record --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Override for src/matching/fn_801E236C.c (draw one queued text record): the record
 * keeps its retail layout, so its next_2C link is a 4-byte guest address (guest.h)
 * and the command count stays at +0x30, where text_allocate_record and text_allocate_record_for_string write it;
 * a host pointer would move it to +0x38. The node's 0xAARRGGBB colour goes into
 * text_tev_colour1 as the word 0xRRGGBBAA, which is what retail's byte copy (bytes 1, 2,
 * 3, 0) leaves on the console; on a little-endian host the byte copy would scramble
 * it. text_draw_queued_character builds the GXColor from that word.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Takes the record's colour when it changed, starts the pen at the record's position
 * (mode 0) or continues from the last record (otherwise), then draws each character
 * code with text_draw_queued_character: 0x000A starts a new line, 0x0020 advances by a space, 0xFFFF
 * and codes from 0x8890 up are skipped. Leaves the pen where the text ended.
 *
 * text_draw_queued_record: draws one queued text record.
 *
 * Game: puts a line of text (dialogue, menus, names) on screen, one character at a time.
 * In: node, the queued record (colour, pen, mode, codes).
 * Out: nothing.
 * Side effects: the pen text_pen_x/y and the line start; draws through
 *   text_draw_queued_character.
 * Confirmed: read from code; with Japanese, the kanji in the opening's dialogue draw (decision
 *   0048, the ja opening run).
 */

void text_draw_queued_record(TextRecord* node) {
    f32 result;
    TextPen values;
    u16* command;
    s32 command_count;

    if (text_last_record_colour != node->style_00.color_00) {
        u32 source;

        text_last_record_colour = node->style_00.color_00;
        /* Retail copies bytes 1, 2, 3, 0 of the big-endian word: ARGB to RGBA. */
        source = text_last_record_colour;
        text_tev_colour1 = (source << 8) | (source >> 24);
    }

    values = node->style_00.pen_04;

    if (node->mode_28 == 0) {
        text_pen_line_start_x = ((f32*)&values)[0];
        text_pen_x = ((f32*)&values)[0];
        text_pen_y = ((f32*)&values)[1];
    } else {
        ((f32*)&values)[0] = text_pen_x;
        ((f32*)&values)[1] = text_pen_y;
    }

    command_count = node->count_30;
    command = node->codes_32;
    while (command_count > 0) {
        u16 code = *command;

        if (code == 0x000A) {
            ((f32*)&values)[1] += 24.0f * ((f32*)&values)[4];
            ((f32*)&values)[0] = text_pen_line_start_x;
        } else if (code == 0x0020) {
            ((f32*)&values)[0] += 12.0f * ((f32*)&values)[3];
        } else if (code != 0xFFFF && (code < 0x8890 || skies_language_japanese())) {
            /* skies: language. The Japanese executable's text_draw_queued_record (0x801E2248)
             * has no 0x8890 cutoff: FontData.JP holds the kanji from 0x889F (decision 0048). */
            text_draw_queued_character(code, (const TextPen *)&values.x, &values.x, &result);
        }

        command++;
        command_count--;
    }

    text_pen_x = ((f32*)&values)[0];
    text_pen_y = ((f32*)&values)[1];
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x801E24E8: place a character's quad --- */

void text_place_character_quad(s32 mode, s32 glyph, const TextPen* input,
                 TextQuad* quad, f32* width, f32* height,
                 f32 glyph_width, f32 glyph_height) {
    f32* tail;
    f32 first_z;

    /* skies: language. The European executable's copy (0x801E4214) has no test of the code:
     * every single-byte character is a half of a pair glyph. */
    if (mode == 0 && (((u32)glyph & 0xFFFF) < 0x80 || single_byte_text())) {
        quad->first.x = input->x;
        quad->first.y = input->y;
        if ((((s32)glyph & 0xFFFF) % 2) == 0) {
            first_z = 0.0f;
        } else {
            first_z = 0.5f;
        }
        quad->first.s = first_z;
        tail = &quad->fourth.x;
        quad->first.t = 0.0f;

        /* skies: language. A letter is 12 wide whatever scale_x says (message windows use 2 for
         * their spaces), except in a name text_queue_fitted narrowed. */
        quad->second.x = input->x + (input->scale_x < 1.0f && skies_language_fan_text() ? 12.0f * input->scale_x : 12.0f);
        quad->second.y = input->y;
        quad->second.s = 0.5f + quad->first.s;
        quad->second.t = 0.0f;

        quad->third.x = quad->second.x;
        quad->third.y = input->y + 24.0f;
        quad->third.s = quad->second.s;
        quad->third.t = 1.0f;

        quad->fourth.x = input->x;
        quad->fourth.y = quad->third.y;
        quad->fourth.s = quad->first.s;
        quad->fourth.t = 1.0f;
    } else {
        f32 texture_height = glyph_width / 24.0f;

        quad->first.x = input->x;
        tail = &quad->fourth.x;
        quad->first.y = input->y;
        quad->first.s = 0.0f;
        quad->first.t = 0.0f;

        quad->second.x = input->x + glyph_width;
        quad->second.y = input->y;
        quad->second.s = texture_height;
        quad->second.t = 0.0f;

        quad->third.x = quad->second.x;
        quad->third.y = input->y + glyph_height;
        quad->third.s = texture_height;
        quad->third.t = 1.0f;

        quad->fourth.x = input->x;
        quad->fourth.y = quad->third.y;
        quad->fourth.s = 0.0f;
        quad->fourth.t = 1.0f;
    }

    *width = tail[-4];
    *height = tail[-3];
}

/* --- 0x801E2640: expand a run-length coded glyph --- */

void text_expand_glyph(u8 *dst, const u8 *src) {
    u32 total;

    total = 0;
    while (total < 0x120) {
        u32 i;
        u32 value;
        u32 count;

        count = src[1];
        i = 0;
        value = src[0];
        src += 2;
        while (i < count) {
            *dst = value;
            dst++;
            total++;
            i++;
        }
    }
}

/* --- 0x801E26E0: look up a character's glyph in FontData.US --- */

/*
 * skies: language. Japanese (decision 0048): the glyph of a JIS level 1 kanji in FontData.jp.
 *
 * The Japanese executable's text_find_glyph (0x801E25B4) searches 25 ranges where the US one
 * searches four: the US four, then 21 that lay the kanji 0x8890..0x9872 out in tables 2 to 7,
 * 192 glyphs a lead byte (trail bytes 0x40..0xFF; the first lead byte starts at 0x90), each
 * table filled before the next. This computes the same glyph from that rule and the font's own
 * table counts, rather than carrying the executable's table (checked equal for every code from
 * 0x8890 to 0x9872, decision 0048). Returns 0 for a code outside the kanji.
 */
static FontGlyph *japanese_kanji_glyph(FontTable *tables, int code_in) {
    u32 code = (u16)code_in;
    u32 lead = code >> 8;
    u32 trail = code & 0xFF;
    u32 slot;
    u32 table;

    if (code < 0x8890 || code > 0x9872 || trail < 0x40) {
        return 0;
    }
    slot = lead == 0x88 ? trail - 0x90 : 112 + (lead - 0x89) * 192 + (trail - 0x40);
    for (table = 2; table < font_file->table_count_0C; table++) {
        if (slot < tables[table].count_04) {
            return (FontGlyph *)HOST(tables[table].glyphs_00) + slot;
        }
        slot -= tables[table].count_04;
    }
    return 0;
}

/*
 * Override for src/matching/fn_801E26E0.c (look up a character's glyph in
 * FontData.US): the font's table, glyph-table and bitmap slots are 4-byte guest
 * addresses (guest.h), as the relocation font_relocate leaves them; the decomp's
 * pointer members would read 8 bytes and move every later field on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions;
 * "Recovered 2026-09-27 (batch 11)", font_relocate.
 *
 * ASCII 0x20..0x7F comes from table 0, two characters per glyph; other codes from the
 * table and base of the first of the four ranges in font_glyph_ranges that holds them, else
 * from table 1 at the index the fifteen-entry special list font_special_glyphs gives. Sets
 * *packed when the glyph's bitmap is run-length coded and returns the bitmap. A code
 * in no table returns 0 (porting rules: "Retail bugs the port must handle",
 * text_find_glyph: retail returns an unassigned glyph). With Japanese, a kanji comes from
 * FontData.jp's tables 2 to 7 (japanese_kanji_glyph) before the special list is searched.
 *
 * text_find_glyph: finds a character's glyph bitmap in the loaded font.
 *
 * Game: every character the game draws comes through here.
 * In: code_wide, the character code (ASCII, or a two-byte Shift-JIS code); packed, the flag out.
 * Out: the glyph's bitmap, or 0; *packed set when the bitmap is run-length coded.
 * Side effects: none.
 * Confirmed: read from code; with Japanese, the opening's kanji draw (decision 0048).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void *text_find_glyph(int code_wide, s32 *packed)
{
    u16 code = (u16)code_wide; /* skies: narrowed on entry, as on PowerPC */
    FontTable *tables;
    FontGlyph *glyph = 0;
    u32 i;
    FontRange *range;
    s32 found;
    FontSpecial *special;

    tables = HOST(font_file->tables_08);

    /* skies: language. The European executable has no text_find_glyph: its
     * text_draw_queued_character (0x801E3D18, at 0x801E3D90) takes every byte from
     * FontData.EU's one table, two characters a glyph from 0x20 (0x20..0xFF, 112 glyphs). A
     * control byte below 0x20 gets no glyph, as in the US path below. A language mod over the
     * US disc reads single bytes too, and FontData.US's table stops at 0x7F: the rest are
     * skies_language_glyph's. */
    if (single_byte_text()) {
        if (code >= 0x20 && (u32)(code - 0x20) / 2 < tables[0].count_04) {
            glyph = HOST(tables[0].glyphs_00);
            glyph += (s32)(code - 0x20) / 2;
        }
    } else if (code >= 0x20 && code < 0x80) {
        glyph = HOST(tables[0].glyphs_00);
        glyph += (s32)(code - 0x20) / 2;
    } else {
        i = 0;
        range = font_glyph_ranges;
        found = 0;
        do {
            if (range->low_00 <= code && code <= range->high_02) {
                glyph = HOST(tables[range->table_04].glyphs_00);
                glyph += range->base_06 + (code - range->low_00);
                found = 1;
            } else {
                i++;
                range++;
            }
        } while (i < 4 && found == 0);
        if (found == 0 && skies_language_japanese()) {
            glyph = japanese_kanji_glyph(tables, code);
            found = glyph != 0;
        }
        if (found == 0) {
            i = 0;
            special = font_special_glyphs;
            do {
                if (code == special->code_00) {
                    glyph = HOST(tables[1].glyphs_00);
                    glyph += special->index_02;
                    found = 1;
                } else {
                    i++;
                    special++;
                }
            } while (i < 15 && found == 0);
        }
    }
    if (glyph == 0) {
        /* A code in no table (a control byte such as 0x01 in message text): retail
         * returns whatever its glyph register held; the port returns no glyph, which
         * text_draw_queued_character skips. */
        *packed = 0;
        return 0;
    }
    *packed = glyph->packed_00 != 0;
    return HOST(glyph->bitmap_04);
}

/* --- 0x801E2800: allocate a text record for up to `limit` characters --- */

/*
 * Override for src/matching/fn_801E2800.c (allocate a text record for up to `limit`
 * characters): the heap index text_heap is a 4-byte int, which the decomp declares
 * as a pointer and a 64-bit host would read as 8 bytes. The record is addressed at its
 * retail offsets and needs no change.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Decodes `text` (ASCII bytes, and two-byte Shift-JIS codes with lead bytes
 * 0x81..0x98; other bytes become 0x8197) up to its end or `limit` printable
 * characters, allocates a record with room for the codes from the heap in
 * text_heap, and stores the count at +0x30 and the codes from +0x32. Returns 0 for
 * empty text or a failed allocation.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 *
 * text_allocate_record: allocate a text record for up to `limit` characters.
 * Game: the record behind text queued with a length limit (text_queue_at_pen, text_queue_limited).
 * In: text; limit, the most printable characters.
 * Out: the record, or 0.
 * Side effects: allocates from heap text_heap; with --widescreen, remembers the edge
 *   pin of the drawer queuing it (skies_widescreen_text_queued; port only).
 * Confirmed: read from code; docs/widescreen.md "Edge pinning".
 */

static inline u32 text_allocate_record_next(u8 **cursor)
{
    u32 result;
    u8 lead;
    s8 trail;

    lead = **cursor;
    result = lead;
    if (lead < 0x80 || single_byte_text()) { /* skies: language */
        (*cursor)++;
    } else if (lead >= 0x81 && lead <= 0x98) {
        (*cursor)++;
        trail = **cursor;
        result = (u32)(((u16)lead << 8) | (u8)trail);
        (*cursor)++;
    } else {
        result = 0x8197;
    }
    return result;
}

TextRecord *text_allocate_record(u8 *text, int limit_wide)
{
    s16 limit = (s16)limit_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 count = 0;
    u8 *cursor = text = (u8 *)skies_language_string((const char *)text); /* skies: language */
    u32 code;
    TextRecord *buffer;
    u16 *output;
    s32 i;

    while (((code = text_allocate_record_next(&cursor)) & 0xFFFF) != 0) {
        if ((u16)code != 0xA) {
            limit--;
            if (limit <= 0) {
                break;
            }
        }
        count++;
    }
    if (count == 0) {
        return 0;
    }
    buffer = heap_allocate_zeroed(text_heap, ((count + 1) / 2) * 4 + 0x34);
    if (buffer == 0) {
        return 0;
    }
    cursor = text;
    buffer->count_30 = count;
    output = buffer->codes_32;
    for (i = 0; i < count; i++) {
        *output++ = (u16)text_allocate_record_next(&cursor);
    }
    skies_widescreen_text_queued(buffer); /* skies: --widescreen edge pin */
    return buffer;
}

/* --- 0x801E2944: allocate a text record for a whole string --- */

/*
 * Override for src/matching/fn_801E2944.c (allocate a text record for a whole string):
 * the heap index text_heap is a 4-byte int, which the decomp declares as a pointer
 * and a 64-bit host would read as 8 bytes. The record is addressed at its retail
 * offsets and needs no change.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Counts the characters of `text` (two bytes for each byte from 0x80), allocates a
 * record with room for their codes from the heap in text_heap, and stores the count
 * at +0x30 and the codes (ASCII, Shift-JIS with lead bytes 0x81..0x98, else 0x8197)
 * from +0x32. Returns 0 for null or empty text or a failed allocation.
 *
 * text_allocate_record_for_string: allocate a text record for a whole string.
 * Game: the record behind most queued text (text_queue_at_position and the others that queue it).
 * In: text, a zero-terminated string.
 * Out: the record, or 0.
 * Side effects: allocates from heap text_heap; with --widescreen, remembers the edge
 *   pin of the drawer queuing it (skies_widescreen_text_queued; port only).
 * Confirmed: read from code; docs/widescreen.md "Edge pinning".
 */

static inline u32 text_allocate_record_for_string_next(u8 **cursor)
{
    u32 result;
    u8 lead;
    s8 trail;

    lead = **cursor;
    result = lead;
    if (lead < 0x80 || single_byte_text()) { /* skies: language */
        (*cursor)++;
    } else if (lead >= 0x81 && lead <= 0x98) {
        (*cursor)++;
        trail = **cursor;
        result = (u32)(((u16)lead << 8) | (u8)trail);
        (*cursor)++;
    } else {
        result = 0x8197;
    }
    return result;
}

static inline s32 text_allocate_record_for_string_count(u8 *text, s32 length)
{
    s32 count;
    s32 i;
    u8 *cursor;

    count = 0;
    cursor = text;
    for (i = 0; i < length; i++) {
        if (*cursor >= 0x80 && !single_byte_text()) { /* skies: language */
            i++;
            cursor++;
        }
        count++;
        cursor++;
    }
    return count;
}

static inline void text_allocate_record_for_string_decode(TextRecord *buffer, u8 *text, s32 count)
{
    u8 *cursor;
    u16 *code;
    s32 i;

    cursor = text;
    buffer->count_30 = count;
    code = buffer->codes_32;
    for (i = 0; i < count; i++) {
        *code++ = text_allocate_record_for_string_next(&cursor);
    }
}

TextRecord *text_allocate_record_for_string(u8 *text)
{
    s32 length;
    s32 count;
    TextRecord *buffer;

    if (text == 0) {
        return 0;
    }
    text = (u8 *)skies_language_string((const char *)text); /* skies: language */
    length = strlen((const char *)text);
    count = text_allocate_record_for_string_count(text, length);
    if (count == 0) {
        return 0;
    }
    buffer = heap_allocate_zeroed(text_heap, ((count + 1) / 2) * 4 + 0x34);
    if (buffer == 0) {
        return 0;
    }
    text_allocate_record_for_string_decode(buffer, text, count);
    skies_widescreen_text_queued(buffer); /* skies: --widescreen edge pin */
    return buffer;
}

/* --- 0x801E2A60: queue a text record that continues at the pen --- */

/*
 * Override for src/matching/fn_801E2A60.c (queue a text record that continues at the
 * pen): the record keeps its retail layout, so its next link at +0x2C is a 4-byte
 * guest address (guest.h); a host pointer would sit at +0x30, where text_allocate_record and
 * text_allocate_record_for_string store the character count. The list's head and tail (text_queue_head,
 * text_queue_tail) stay host pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Copies up to `limit` characters of `text` into a new record (text_allocate_record), stamps it
 * with the template text_style at (0, 0), appends it to the list headed by
 * text_queue_head (tail text_queue_tail, count text_queue_count) and marks it mode 1, so it
 * draws where the previous record ended.
 */

TextRecord *text_queue_at_pen(const char *text, s32 limit) {
    TextRecord *node;

    if (text == 0) {
        node = 0;
    } else {
        node = text_allocate_record((u8 *)text, limit);
        if (node != 0) {
            f32 zero = 0.0f;

            node->mode_28 = 0;
            node->style_00 = text_style;
            node->style_00.pen_04.x = zero;
            node->style_00.pen_04.y = zero;

            if (text_queue_count != 0) {
                text_queue_tail->next_2C = GUEST(node);
                text_queue_tail = node;
            } else {
                text_queue_tail = node;
                text_queue_head = node;
            }
            node->next_2C = 0;
            text_queue_count++;
        }
    }

    if (node != 0) {
        node->mode_28 = 1;
    }
    return node;
}

/* --- 0x801E2B4C: queue a number as text --- */

/*
 * Override for src/matching/fn_801E2B4C.c (queue a number as text): the record keeps
 * its retail layout, so its next link at +0x2C is a 4-byte guest address (guest.h); a
 * host pointer would sit at +0x30, where text_allocate_record and text_allocate_record_for_string store the
 * character count. The list's head and tail (text_queue_head, text_queue_tail) stay host
 * pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Formats `value` as decimal digits, cut to the width in the low bits of `packed` and
 * space-filled by its 0x8000/0x4000 flags, allocates a record for them (text_allocate_record_for_string),
 * stamps it with the template text_style at (x, y) and appends it to the list headed
 * by text_queue_head (tail text_queue_tail, count text_queue_count).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline TextRecord *emit_number(int x_wide, int y_wide, const char *text) {
    s16 x = (s16)x_wide; s16 y = (s16)y_wide; /* skies: narrowed on entry, as on PowerPC */
    TextRecord *node;
    if (text == 0) {
        return 0;
    }
    node = text_allocate_record_for_string((u8 *)text);
    if (node != 0) {
        node->mode_28 = 0;
        node->style_00 = text_style;
        node->style_00.pen_04.x = (f32)x;
        node->style_00.pen_04.y = (f32)y;
        if (text_queue_count != 0) {
            text_queue_tail->next_2C = GUEST(node);
            text_queue_tail = node;
        } else {
            text_queue_tail = node;
            text_queue_head = node;
        }
        node->next_2C = 0;
        text_queue_count++;
    }
    return node;
}

static inline s32 number_start(signed char *text, int flags_wide, s32 length, s32 width, s32 first) {
    u16 flags = (u16)flags_wide; /* skies: narrowed on entry, as on PowerPC */
    s32 start;
    s32 i;
    signed char *pad;

    if (flags & 0x8000) {
        if (flags & 0x4000) {
            start = length - width;
            if (start < 0) start = 0;
            pad = text + start;
            for (i = start; i < first; i++) *pad++ = ' ';
            if (first < start) start = first;
        } else {
            start = first;
        }
    } else {
        start = length - width;
        if (start < 0) start = 0;
        else if (first < start) start = first;
    }
    return start;
}

TextRecord *text_queue_number(s32 x, s32 y, u32 value, u32 packed) {
    signed char text[16];
    u32 divisor;
    u16 flags;
    signed char *digit;
    s32 length;
    s32 first;
    s32 start;
    s32 width;
    flags = packed;
    divisor = 1000000000;
    width = packed & 0x3FFF;
    first = -1;
    length = 0;
    digit = text;
    while (divisor != 0) {
        *digit = value / divisor + '0';
        if (*digit != '0' && first < 0) first = length;
        value %= divisor;
        digit++;
        length++;
        divisor /= 10U;
    }
    if (first < 0) first = length - 1;
    text[length] = 0;
    start = number_start(text, flags, length, width, first);
    return emit_number(x, y, (const char *)text + start);
}

/* --- 0x801E2DB4: queue up to `limit` characters of text at a position --- */

/*
 * Override for src/matching/fn_801E2DB4.c (queue up to `limit` characters of text at a
 * position): the record keeps its retail layout, so its next link at +0x2C is a 4-byte
 * guest address (guest.h); a host pointer would sit at +0x30, where text_allocate_record and
 * text_allocate_record_for_string store the character count. The list's head and tail (text_queue_head,
 * text_queue_tail) stay host pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Copies up to `limit` characters of `text` into a new record (text_allocate_record), stamps it
 * with the template text_style at (x, y) and appends it to the list headed by
 * text_queue_head (tail text_queue_tail, count text_queue_count).
 */

TextRecord *text_queue_limited(s32 x, s32 y, const char *text, s32 limit) {
    TextRecord *node;

    if (text == 0) {
        node = 0;
    } else {
        node = text_allocate_record((u8 *)text, limit);
        if (node != 0) {
            node->mode_28 = 0;
            node->style_00 = text_style;
            node->style_00.pen_04.x = (f32)(s16)x;
            node->style_00.pen_04.y = (f32)(s16)y;

            if (text_queue_count != 0) {
                text_queue_tail->next_2C = GUEST(node);
                text_queue_tail = node;
            } else {
                text_queue_tail = node;
                text_queue_head = node;
            }
            node->next_2C = 0;
            text_queue_count++;
        }
    }

    return node;
}

/* --- 0x801E2EE4: queue text at a position --- */

/*
 * Override for src/matching/fn_801E2EE4.c (queue text at a position): the record keeps
 * its retail layout, so its next link at +0x2C is a 4-byte guest address (guest.h); a
 * host pointer would sit at +0x30, where text_allocate_record and text_allocate_record_for_string store the
 * character count. The list's head and tail (text_queue_head, text_queue_tail) stay host
 * pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Copies `text` into a new record (text_allocate_record_for_string), stamps it with the template
 * text_style at (x, y) and appends it to the list headed by text_queue_head (tail
 * text_queue_tail, count text_queue_count).
 */

TextRecord *text_queue_at_position(s32 x, s32 y, const char *text) {
    TextRecord *node;

    if (text == 0) {
        return 0;
    }

    node = text_allocate_record_for_string((u8 *)text);
    if (node != 0) {
        node->mode_28 = 0;
        node->style_00 = text_style;
        node->style_00.pen_04.x = (f32)(s16)x;
        node->style_00.pen_04.y = (f32)(s16)y;

        if (text_queue_count != 0) {
            text_queue_tail->next_2C = GUEST(node);
            text_queue_tail = node;
        } else {
            text_queue_tail = node;
            text_queue_head = node;
        }
        node->next_2C = 0;
        text_queue_count++;
    }

    return node;
}

/*
 * text_queue_fitted (port): text in a column.
 * Game: a name beside a number, as in the item lists.
 * In: position, text, and the letters the column has room for.
 * Out: the record, or 0.
 * Side effects: as text_queue_at_position. A player's translation (decision 0058) longer than
 *   the column is drawn with narrower letters; everything else as retail draws it.
 * Confirmed: captures of the Brazilian Portuguese disc's key items (2026-12-25).
 */
TextRecord *text_queue_fitted(s32 x, s32 y, const char *text, s32 letters) {
    TextRecord *node = text_queue_at_position(x, y, text);
    if (node != 0 && skies_language_fan_text() && node->count_30 > letters) {
        node->style_00.pen_04.scale_x *= (f32)letters / (f32)node->count_30;
    }
    return node;
}

/* --- 0x801E3010: add a debug text line --- */

/*
 * Override for src/matching/fn_801E3010.c: CodeWarrior varargs (__builtin_va_info)
 * replaced by <stdarg.h>; the record keeps its retail layout, so its next link at
 * +0x2C is a 4-byte guest address (guest.h), where a host pointer would sit at +0x30
 * over the character count text_allocate_record_for_string stores. Behaviour otherwise as the decomp unit.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Formats a debug text line, allocates a node for it (text_allocate_record_for_string), stamps it with
 * the template text_style at (x, y) and appends it to the list headed by
 * text_queue_head (tail text_queue_tail, count text_queue_count).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * text_add_debug_line: adds a formatted debug text line to the on-screen debug list.
 *
 * Game: none in normal play (debug text; inferred).
 * In: x_wide, y_wide (narrowed); format and its arguments.
 * Out: the new node.
 * Side effects: allocates a node (text_allocate_record_for_string), stamps it with text_style at (x, y) and
 *   appends it to the list text_queue_head (tail text_queue_tail, count text_queue_count).
 * Confirmed: read from code; one of the six vsprintf wrappers needing <stdarg.h>
 *   (the development notes, Prelude). Override since the milestone 2 import (PR #44).
 */
TextRecord *text_add_debug_line(int x_wide, int y_wide, const char *format, ...)
{
    s16 x = (s16)x_wide; s16 y = (s16)y_wide; /* skies: narrowed on entry, as on PowerPC */
    char buffer[0x100];
    va_list arguments;
    TextRecord *node;

    format = skies_language_string(format); /* skies: language */
    va_start(arguments, format);
    /* Retail's vsprintf is unbounded; the host truncates at the buffer instead. */
    vsnprintf(buffer, sizeof(buffer), format, arguments);
    va_end(arguments);

    node = text_allocate_record_for_string((u8 *)buffer);
    if (node != 0) {
        node->mode_28 = 0;
        node->style_00 = text_style;
        node->style_00.pen_04.x = (f32)x;
        node->style_00.pen_04.y = (f32)y;
        if (text_queue_count != 0) {
            text_queue_tail->next_2C = GUEST(node);
            text_queue_tail = node;
        } else {
            text_queue_tail = node;
            text_queue_head = node;
        }
        node->next_2C = 0;
        text_queue_count++;
    }
    return node;
}

/* --- 0x801E31B4: copy Shift-JIS text --- */

/*
 * Override for src/matching/fn_801E31B4.c (copy Shift-JIS text, sanitising lead
 * bytes): returns the advanced destination. Retail keeps `destination` in r3 and
 * advances it in place, so r3 at return points past the last byte written, and its
 * caller message_window_apply_control_node declares the function `char *` and terminates the copy there.
 * The decomp's `void` left the host caller a stale register: it wrote the
 * terminator over the first byte, and the message window lost the speaker's name.
 * Port rule: preserve retail ABI and data assumptions (caller/callee prototype
 * mismatches; see the development notes).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/*
 * text_copy_shift_jis: copies Shift-JIS text, sanitising lead bytes, and returns the end.
 *
 * Game: copies the speaker's name into a message window (caller message_window_apply_control_node).
 * In: destination, source, count_wide (narrowed).
 * Out: the advanced destination, past the last byte written.
 * Side effects: writes destination.
 * Confirmed: with the decomp's void the dialog lost the speaker's name in New Game's message
 *   windows; fixed in PR #12 (the development notes, "A caller can use a return value the
 *   callee's decomp source hides").
 */
u8 *text_copy_shift_jis(u8 *destination, u8 *source, int count_wide)
{
    s16 count = (s16)count_wide; /* skies: narrowed on entry, as on PowerPC */
    u32 first;
    u32 code;
    s32 remaining;

    if ((remaining = count) <= 0) {
        return destination;
    }
    do {
        first = *source;
        code = first;
        if (first < 0x80 || single_byte_text()) { /* skies: language */
            source++;
        } else if (first >= 0x81 && first <= 0x98) {
            code = (u16)(first << 8) | source[1];
            source += 2;
        } else {
            code = 0x8197;
        }
        if ((u16)code >= 0x100) {
            destination[0] = (u16)code >> 8;
            destination[1] = code;
            destination += 2;
        } else {
            destination[0] = code;
            destination++;
        }
        remaining--;
        if ((u16)code == 0) {
            return destination;
        }
    } while (remaining > 0);
    return destination;
}

/* --- 0x801E323C: length of a string --- */

unsigned int text_string_length(const char *string) {
    return strlen(string);
}

/* --- 0x801E325C: read one character code --- */

u32 text_read_character_code(u8 **cursor) {
    u32 result;
    u8 lead;
    s8 trail;

    lead = **cursor;
    result = lead;
    if (lead < 0x80 || single_byte_text()) { /* skies: language */
        (*cursor)++;
    } else if (lead >= 0x81 && lead <= 0x98) {
        (*cursor)++;
        trail = **cursor;
        result = (u32)(((u16)lead << 8) | (u8)trail);
        (*cursor)++;
    } else {
        result = 0x8197;
    }
    return result;
}

/* --- 0x801E32C4: copy the current style --- */

void text_style_copy(TextStyle* destination) {
    *destination = text_style;
}

/* --- 0x801E3320: set the style's scales --- */

/*
 * Sets the text template's two scale floats (+0x10, +0x14; default 1.0f)
 * used by records queued afterwards.
 */
void text_style_set_scales(f32 scale_x, f32 scale_y) {
    text_style.pen_04.scale_x = scale_x;
    text_style.pen_04.scale_y = scale_y;
}

/* --- 0x801E3334: set the style's depth --- */

/*
 * Sets the text template depth value (+0x0C), which the text renderer maps
 * through screen_depth_map_range; callers save/restore it with text_style_get_depth.
 */
void text_style_set_depth(f32 saved) {
    text_style.pen_04.depth = saved;
}

/* --- 0x801E3344: the style's depth --- */

/* Returns the text template depth value (+0x0C). */
f32 text_style_get_depth(void) {
    return text_style.pen_04.depth;
}

/* --- 0x801E3354: set the style's colour --- */

/* Sets the text template colour word (+0x00; default 0xFFC0C0C0). */
void text_style_set_colour(s32 color) {
    text_style.color_00 = color;
}

/* --- 0x801E3360: pop colours from the colour stack --- */

void text_colour_stack_pop(int amount) {
    int count;

    if (amount <= 0) {
        return;
    }
    count = text_colour_depth;
    if (count - amount < 0) {
        return;
    }
    count -= amount;
    text_colour_depth = count;
    text_style.color_00 = colour_stack[count];
}

/* --- 0x801E3398: push the colour on the colour stack --- */

void text_colour_stack_push(void) {
    int count = text_colour_depth;

    if (count >= 8) {
        return;
    }
    colour_stack[count] = text_style.color_00;
    text_colour_depth = count + 1;
}

/* --- 0x801E33C8: relocate the loaded FontData.US --- */

/*
 * Override for src/matching/fn_801E33C8.c (relocate the loaded FontData.US): the file
 * is put into host byte order first (font_data.h), and its table, glyph-table and
 * bitmap offsets become guest addresses (guest.h) in their 4-byte slots, which cannot
 * hold a host pointer. The magic's bytes come from the value of font_file_magic, which
 * the retail image keeps in host order, most significant byte first as the console
 * reads them.
 * Port rule: preserve retail ABI and data assumptions;
 * "Recovered 2026-09-27 (batch 11)", font_relocate; plan section 5.3.
 *
 * Checks the "AFNT" magic, then turns the header's table offset, each table's glyph
 * offset and each glyph's bitmap offset into addresses by adding the file's base. A
 * file without the magic is left as it is. Not idempotent: font_loader_step_finish calls it once
 * per load.
 */

/*
 * Relocates a loaded "AFNT" font image in place: turns the entry-table,
 * entry-target and child +0x04 offsets into absolute (guest) addresses. Not idempotent.
 */
void font_relocate(FontFile *header) {
    u32 magic;
    int matched;
    u8 magic_bytes[4];

    /* font_file_magic holds "AFNT" ('A' in the most significant byte). */
    magic = font_file_magic;
    magic_bytes[0] = (u8)(magic >> 24);
    magic_bytes[1] = (u8)(magic >> 16);
    magic_bytes[2] = (u8)(magic >> 8);
    magic_bytes[3] = (u8)magic;
    if (header->magic[0] != magic_bytes[0]) {
        matched = 0;
    } else if (header->magic[1] != magic_bytes[1]) {
        matched = 0;
    } else if (header->magic[2] != magic_bytes[2]) {
        matched = 0;
    } else if (header->magic[3] != magic_bytes[3]) {
        matched = 0;
    } else {
        matched = 1;
    }

    if (matched != 0) {
        u32 i;
        u32 j;
        FontTable *entry;

        skies_font_data_to_host(header, FONT_DATA_SIZE);

        header->tables_08 = GUEST((u8 *)header + header->tables_08);
        entry = HOST(header->tables_08);

        for (i = 0; i < header->table_count_0C; entry++, i++) {
            FontGlyph *child;

            entry->glyphs_00 = GUEST((u8 *)header + entry->glyphs_00);
            child = HOST(entry->glyphs_00);

            for (j = 0; j < entry->count_04; j++, child++) {
                child->bitmap_04 = GUEST((u8 *)header + child->bitmap_04);
            }
        }
    }
}

/* --- 0x801E34AC: is FontData.US loaded? --- */

int font_is_loaded(void) {
    return font_loader_state >= 3;
}

/* --- 0x801E34C8: reset the text display state --- */

/*
 * Override for src/matching/fn_801E34C8.c (reset the text display state): the text
 * list's tail and head, text_queue_tail and text_queue_head, are pointers (the queue units
 * text_queue_at_pen .. text_add_debug_line and the drain text_draw_queued_records store and follow them), so they
 * are cleared whole; the decomp declares them s32, which on a 64-bit host clears half
 * of each. memset takes the console's 32-bit length (the prelude's skies_memset).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Restores the text template text_style (colour 0xFFC0C0C0, scales 1, the default
 * depth, and the dimensions screen_width_pixels/screen_height_pixels), empties the text list and
 * clears the colour stack colour_stack.
 */

void text_reset_display_state(void) {
    float field_18_20;
    float field_10_14;

    field_10_14 = 1.0f;
    field_18_20 = 0.0f;
    text_style.color_00 = -0x3F3F40;
    text_style.pen_04.scale_y = field_10_14;
    text_style.pen_04.scale_x = field_10_14;
    text_style.pen_04.left = field_18_20;
    text_style.pen_04.right = screen_width_pixels;
    text_style.pen_04.top = field_18_20;
    text_style.pen_04.bottom = screen_height_pixels;
    text_style.pen_04.depth = -1.0699999f;
    text_queue_tail = 0;
    text_queue_head = 0;
    text_queue_count = 0;
    text_colour_depth = 0;
    memset(colour_stack, 0, 0x20);
}

/* --- 0x801E3580: free the fonts --- */

/*
 * Frees the font buffer, the 0x24000-byte buffer and the secondary
 * allocation from text_setup_console_font, and resets the font loader to state 0.
 */
void font_free_all(void) {
    void *handle;

    handle = font_file;
    if (handle != 0) {
        heap_free(text_heap, handle);
        font_file = 0;
    }

    handle = glyph_ring;
    if (handle != 0) {
        heap_free(text_heap, handle);
        glyph_ring = 0;
    }

    handle = console_font;
    if (handle != 0) {
        heap_free(main_heap, handle);
        console_font = 0;
    }

    text_glyph_ring_slot = 0;
    font_loader_state = 0;
}

/* --- 0x801E35FC: step the font loader --- */

/*
 * Steps the font loader: states 0..2 run font_loader_steps[state] (open/read,
 * wait, finish) and return 0; state 3 (loaded) returns 1.
 */
s32 font_loader_step(void) {
    s32 state = font_loader_state;

    if (state < 3) {
        font_loader_steps[state]();
        return 0;
    }

    return 1;
}

/* --- 0x801E3648: font loader step 2: relocate and finish --- */

/*
 * Font loader state 2: closes FontData.US, relocates the loaded font,
 * frees the secondary buffer and marks the font loaded (state 3).
 */
void font_loader_step_finish(void) {
    void *handle;

    /* DVDClose on the file-info block. */
    fn_8023A8E0(font_file_info);
    font_relocate(font_file);

    handle = console_font;
    if (handle != 0) {
        heap_free(main_heap, handle);
        console_font = 0;
    }

    font_loader_state = 3;
}

/* --- 0x801E369C: font loader step 1: wait --- */

/* Font loader state 1: waits for the DVD callback font_read_callback. */
void font_loader_step_wait(void) {
}

/* --- 0x801E36A0: open FontData.US and start its read --- */

/*
 * Font loader state 0: opens "FontData.US" from the root directory and
 * starts an async read of 0x13020 bytes into font_file (retried if open fails).
 */
/*
 * skies: language. The European executable's font_loader_open (0x801E51DC) opens
 * "FontData.EU" and reads 0x6780 bytes, the file's size; text_setup_console_font's buffer
 * stays the US size, which holds it.
 */
extern const char *skies_language_font_file(void);
#define FONT_DATA_EU_SIZE 0x6780

/*
 * skies: language. The Japanese executable's font_loader_open (0x801E3574) opens
 * "FontData.JP" and reads 0xE3860 bytes (FONT_DATA_SIZE with Japanese; decision 0048); the
 * port opens the name the language gives, FontData.jp as the Japanese disc spells it. A
 * language mod over the US disc reads the US font (decision 0058).
 *
 * font_loader_open: font loader state 0.
 *
 * Game: starts reading the game's font at boot.
 * In: none (font_file, the buffer text_setup_console_font allocated).
 * Out: nothing.
 * Side effects: opens the font into font_file_info and starts its read; font_loader_state 1
 *   once the open succeeds (retried each frame until then).
 * Confirmed: read from code; the English, European and Japanese fonts load (decisions 0046,
 *   0048).
 */
void font_loader_open(void) {
    const char *path = single_byte_text() || skies_language_japanese() ? skies_language_font_file() : font_file_path;
    const int european = single_byte_text() && strcmp(path, "FontData.EU") == 0;

    disc_change_to_saved_directory();
    if (fn_8023A818((char *)path, font_file_info) != 0) {
        /* DVDReadAsyncPrio(file, buffer, length, offset 0, callback, prio 2). */
        fn_8023AB88(font_file_info, font_file, european ? FONT_DATA_EU_SIZE : FONT_DATA_SIZE, 0,
                    font_read_callback, 2);
        font_loader_state = 1;
    }
}

/* --- 0x801E370C: font read callback --- */

/*
 * DVD read completion callback: moves the font loader to state 2.
 * The read result is ignored.
 */
void font_read_callback(void) {
    font_loader_state = 2;
}

/* --- 0x801E3718: console font and text buffer setup --- */

/*
 * Override for src/matching/fn_801E3718.c (console font setup): the scratch buffer
 * OSLoadFont decompresses through stays a pointer. Retail keeps it in the u32 local
 * that held its size, so on a 64-bit host the free gets a truncated address. The text
 * list's tail text_queue_tail is a pointer like its head, and is cleared whole.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Allocates the FontData.US buffer (0x13020, font_loader_open's read length) and the
 * glyph buffer from the heap in text_heap, then the IPL font and its scratch
 * buffer, sized by the font encoding, from the heap in main_heap; loads the font,
 * frees the scratch buffer and resets the text display state.
 */

/*
 * text_setup_console_font: sets up the console font and the text buffers at boot.
 *
 * Game: makes text drawable from the first screen: loads the IPL font (the port's
 *   --font file, or the built-in stand-in) for the text shown before FontData.US is read.
 * In: none (the heaps in text_heap and main_heap).
 * Out: nothing.
 * Side effects: allocates the FontData.US buffer (0x13020 bytes; with Japanese 0xE3860, as the
 *   Japanese executable's 0x801E35EC does, decision 0048) and the glyph buffer; loads
 *   the IPL font (OSLoadFont) through a scratch buffer sized by the font encoding, then frees
 *   the scratch buffer; resets the text display state (the list head and tail text_queue_tail).
 * Confirmed: read from code (the development notes, "The console font is not on the disc");
 *   boot runs through it on every launch of the port (README.md, --font).
 */
void text_setup_console_font(void) {
    u32 first_size;
    u32 scratch_size;
    void *scratch;
    f32 zero;
    f32 one;
    text_glyph_ring_slot = 0;
    font_loader_state = 0;
    font_file = heap_allocate_zeroed(text_heap, FONT_DATA_SIZE);
    glyph_ring = heap_allocate_zeroed(text_heap, 0x24000);
    console_font_encoding = fn_80234E58();
    if (console_font_encoding == 1) {
        first_size = 0x90EE4;
        scratch_size = 0x4D000;
    } else {
        scratch_size = 0x3000;
        first_size = 0x10120;
    }
    console_font = heap_allocate_zeroed(main_heap, first_size);
    scratch = heap_allocate_zeroed(main_heap, scratch_size);
    fn_80234F3C(console_font, scratch);
    heap_free(main_heap, scratch);
    one = 1.0f;
    zero = 0.0f;
    text_style.color_00 = 0xFFC0C0C0;
    text_style.pen_04.scale_y = one;
    text_style.pen_04.scale_x = one;
    text_style.pen_04.left = zero;
    text_style.pen_04.right = screen_width_pixels;
    text_style.pen_04.top = zero;
    text_style.pen_04.bottom = screen_height_pixels;
    text_style.pen_04.depth = -1.0699999f;
    text_queue_tail = 0;
    text_queue_head = 0;
    text_queue_count = 0;
    text_colour_depth = 0;
    memset(colour_stack, 0, 0x20);
}
