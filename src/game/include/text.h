/*
 * The text queue (src/engine/text/text.c): what its callers share with it.
 *
 * Text is queued, not drawn: a caller gets back the record it queued and may still
 * change its style before text_draw_queued_records draws the queue at the end of the frame.
 *
 * Only plain C types here, so any source can include it beside its own typedefs.
 */

#ifndef SKIES_TEXT_H
#define SKIES_TEXT_H

#include "guest.h"

/* Where and how text is drawn: the 0x24 bytes of a style after its colour. */
typedef struct TextPen {
    float x;                /* style +0x04 */
    float y;                /* style +0x08 */
    float depth;            /* style +0x0C: mapped to a z by screen_depth_map_range; default lbl_8034BF88 */
    float scale_x;          /* style +0x10: scales a space's advance (skies: below 1, a letter's width in text_queue_fitted); default 1 */
    float scale_y;          /* style +0x14: scales a line's height; default 1 */
    float left;         /* reset to 0 */
    float right;         /* reset to screen_width_pixels */
    float top;         /* reset to 0 */
    float bottom;         /* reset to screen_height_pixels */
} TextPen;

/* The style a record is stamped with when it is queued. text_style is the current one. */
typedef struct TextStyle {
    unsigned int color_00;  /* 0xAARRGGBB; default 0xFFC0C0C0 */
    TextPen pen_04;
} TextStyle;

/*
 * A queued text record, in its retail layout: other units read it in place, so the link
 * is a 4-byte guest address (guest.h). A host pointer there would cover the count.
 */
typedef struct TextRecord {
    TextStyle style_00;
    int mode_28;            /* 0: draw at the style's position; 1: continue where the last record ended */
    GuestPtr next_2C;
    short count_30;         /* character codes that follow */
    unsigned short codes_32[]; /* ASCII, or two-byte Shift-JIS */
} TextRecord;

_Static_assert(sizeof(TextStyle) == 0x28, "a text style is 0x28 bytes");
_Static_assert(__builtin_offsetof(TextRecord, next_2C) == 0x2C, "text record link is at +0x2C");
_Static_assert(__builtin_offsetof(TextRecord, count_30) == 0x30, "text record count is at +0x30");
_Static_assert(__builtin_offsetof(TextRecord, codes_32) == 0x32, "text record codes start at +0x32");

/* Queue text: continuing at the pen, at a position (whole, or up to `limit` characters). */
TextRecord *text_queue_at_pen(const char *text, int limit);
TextRecord *text_queue_limited(int x, int y, const char *text, int limit);
TextRecord *text_queue_at_position(int x, int y, const char *text);
/* skies: language. The same, squeezed to the width of `letters` letters when a player's
 * translation is longer. */
TextRecord *text_queue_fitted(int x, int y, const char *text, int letters);
/* Copy Shift-JIS text, returning the end; a string's length; read one character code. */
unsigned char *text_copy_shift_jis(unsigned char *destination, unsigned char *source, int count_wide);
unsigned int text_string_length(const char *string);
unsigned int text_read_character_code(unsigned char **cursor);
/* Set the current style's scales. */
void text_style_set_scales(float scale_x, float scale_y);

#endif
