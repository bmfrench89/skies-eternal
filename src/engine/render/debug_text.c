/*
 * debug_text: the renderer's own text printing.
 *
 * debug_text_print_formatted formats a string and draws it as textured squares from a 16 by 16 glyph
 * sheet (the texture debug_text_glyph_sheet), at a position in glyph units, in the colour and
 * glyph size the two setters after it keep. It saves the blend and filter it changes
 * and puts them back.
 *
 * The functions are in retail address order (0x80290A60 to 0x80290EA8) and still carry
 * their address names. A comment that begins "Override for" says what the port changed
 * from the decomp's source.
 */

#include <stdarg.h>
#include <stdio.h>

#include "guest.h"
#include "render_texture.h"
#include "render_state.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

extern TextureImage debug_text_glyph_sheet;  /* the glyph sheet */
extern u16 debug_text_saved_blend;           /* the saved logic op, factors, blend type and filter */
extern u16 debug_text_saved_destination_factor;
extern u16 debug_text_saved_source_factor;
extern u16 debug_text_saved_blend_type;
extern u16 debug_text_saved_filter;
extern f32 debug_text_glyph_size;           /* the glyph size in pixels */
extern u32 debug_text_colour;           /* the text colour */
extern f32 text_draw_depth;           /* the depth text is drawn at */

extern s32 strlen(const char *text);
extern void fn_8024E478(int type, int format, u16 count);
extern void render_set_blend_mode(u16 first, u16 second, u16 third, u16 fourth);
extern void render_set_texture_filter(u16 value);
extern void render_texture_init_gx_object(TextureImage *texture, u32 unit);
extern void primitive_apply_pipeline_preset(s32 preset, s32 enabled);
extern void view_load_screen_projection(void);

/* --- 0x80290A60: print formatted text on screen --- */

/*
 * Override for src/matching/fn_80290A60.c: CodeWarrior varargs (__builtin_va_info)
 * replaced by <stdarg.h>, and the write-gather pipe stores routed to aurora's FIFO
 * as the `wgpipe` transform does for decomp units (skies_fifo_*, src/sdk/gx_draw.c).
 * Port rule: preserve retail ABI and data assumptions and "GX FIFO render
 * boundaries".
 */

static inline void GXPosition3f32(f32 x, f32 y, f32 z)
{
    skies_fifo_f32(x);
    skies_fifo_f32(y);
    skies_fifo_f32(z);
}

static inline void GXColor1u32(u32 color)
{
    skies_fifo_u32(color);
}

static inline void GXTexCoord2f32(f32 s, f32 t)
{
    skies_fifo_f32(s);
    skies_fifo_f32(t);
}

/* Draws text as textured quads from a 16x16 glyph sheet (glyph code low nibble =
 * column, high nibble = row). position packs the signed 16-bit x (high half) and
 * y (low half) in glyph units; debug_text_glyph_size is the glyph size in pixels and
 * debug_text_colour the vertex colour. The blend/mode state is saved first and
 * restored afterwards. */
static inline void draw_text(s32 position, const char *text)
{
    const char *p;
    s16 length;
    s16 i;
    s16 x;
    s16 y;

    debug_text_saved_filter = render_state_current.filter;
    debug_text_saved_blend_type = render_state_current.blend_type;
    debug_text_saved_source_factor = render_state_current.source_factor;
    debug_text_saved_destination_factor = render_state_current.destination_factor;
    debug_text_saved_blend = render_state_current.logic_op;
    render_set_texture_filter(0);
    render_set_blend_mode(1, 4, 5, 5);
    render_state_current.min_filter = 0;
    view_load_screen_projection();
    primitive_apply_pipeline_preset(0, 1);
    render_state_current.current_48 = -1;
    render_texture_init_gx_object(&debug_text_glyph_sheet, 0);
    x = (f32)(s16)(position >> 16) * debug_text_glyph_size;
    y = (f32)(s16)(position & 0xFFFF) * debug_text_glyph_size;
    length = strlen(text);
    for (i = 0, p = text; i < length; i++, p++) {
        signed char c;
        f32 u0;
        f32 v0;
        f32 u1;
        f32 v1;
        c = *p;
        u0 = 0.0625f * (f32)(c & 0xF);
        v0 = 0.0625f * (f32)(s16)((c >> 4) & 0xF);
        u1 = 0.0625f + u0;
        v1 = 0.0625f + v0;

        fn_8024E478(0x98, 0, 4);
        {
            f32 z = text_draw_depth;
            u32 color = debug_text_colour;
            f32 size;

            GXPosition3f32(x, y, z);
            GXColor1u32(color);
            GXTexCoord2f32(u0, v0);
            size = debug_text_glyph_size;
            GXPosition3f32(x, y + size, z);
            GXColor1u32(color);
            GXTexCoord2f32(u0, v1);
            GXPosition3f32(x + size, y, z);
            GXColor1u32(color);
            GXTexCoord2f32(u1, v0);
            GXPosition3f32(x + size, y + size, z);
            GXColor1u32(color);
            GXTexCoord2f32(u1, v1);
            x += (s16)size;
        }
    }
    render_set_blend_mode(debug_text_saved_blend_type, debug_text_saved_source_factor, debug_text_saved_destination_factor, debug_text_saved_blend);
    render_set_texture_filter(debug_text_saved_filter);
}

/* printf-style wrapper: formats into a 128-byte buffer and draws it. */
void debug_text_print_formatted(s32 position, const char *format, ...)
{
    char text[128];
    va_list arguments;

    va_start(arguments, format);
    /* Retail's vsprintf is unbounded; the host truncates at the buffer instead. */
    vsnprintf(text, sizeof(text), format, arguments);
    va_end(arguments);
    draw_text(position, text);
}

/* --- 0x80290E98: set the text colour --- */

void debug_text_set_colour(u32 argb) {
    u32 value = argb >> 24;
    value = __rlwimi(value, argb, 8, 0, 23);
    debug_text_colour = value;
}

/* --- 0x80290EA8: set the glyph size in pixels --- */

void debug_text_set_glyph_size(int value_wide) { u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    debug_text_glyph_size = value;
}
