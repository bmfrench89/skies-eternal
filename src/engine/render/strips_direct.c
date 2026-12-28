/*
 * strips_direct: a chunk model's triangle strips, drawn vertex by vertex.
 *
 * The counterpart of strips_indexed.c for models whose vertices the CPU has already
 * transformed or must send itself: each stream index selects a vertex record, and its
 * position (and normal, colour or texture coordinates, by layout) is written to the
 * FIFO in full. One function per vertex layout. The strip stream, `header` and the
 * cull-mode tables are as in strips_indexed.c.
 *
 * The functions are in retail address order (0x802A2394 to 0x802A58DC) and still carry
 * their address names.
 */

#include "vec3f.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

/* The vertex records, named by what they hold and their size. The last word of the
 * 16 and 28-byte records is a packed colour or two packed texture coordinates,
 * depending on the model. */
typedef struct PosVertex16 {
    f32 x, y, z;
    union {
        u32 color;
        u32 texcoords;
    };
} PosVertex16;

typedef struct PosNrmVertex24 {
    f32 x, y, z;
    f32 nx, ny, nz;
} PosNrmVertex24;

typedef struct PosNrmVertex28 {
    f32 x, y, z;
    f32 nx, ny, nz;
    union {
        u32 color;
        u32 texcoords;
    };
} PosNrmVertex28;

extern u32 strip_cull_modes_reversed[][5], strip_cull_modes[][5];   /* cull mode by material mode and chunk_draw_layer */
extern u32 chunk_draw_layer, frame_vertex_count;

extern void fn_8024CD94(u32 attribute, u32 type);
extern void fn_8024D25C(void);
extern void fn_8024D294(u32 format, u32 attribute, int count, u32 type, u8 fraction);
extern void fn_8024DA00(s32 attr, const void *base, u8 stride);
extern void fn_8024E478(int primitive, int format, u16 count);
extern void fn_8024E6DC(s32 mode);
extern void vertex_desc_set_position(u32);
extern void vertex_desc_set_position_colour(u32 first, u32 second);
extern void vertex_desc_set_position_normal_colour(u32 first, u32 second, u32 third);
extern void vertex_desc_set_position_normal(u32 first, u32 second);
extern void vertex_desc_set_position_colour_uv(u32 first, u32 second, u32 third);
extern void vertex_desc_set_position_uv(u32 first, u32 second);
extern void vertex_desc_set_position_normal_colour_uv(u32 first, u32 second, u32 third, u32 fourth);
extern void vertex_desc_set_position_normal_uv(u32 first, u32 second, u32 third);

static inline void GXPosition3f32(f32 x, f32 y, f32 z)
{
    skies_fifo_f32((float)(x));
    skies_fifo_f32((float)(y));
    skies_fifo_f32((float)(z));
}

static inline void GXNormal3f32(f32 x, f32 y, f32 z)
{
    skies_fifo_f32((float)(x));
    skies_fifo_f32((float)(y));
    skies_fifo_f32((float)(z));
}

static inline void GXColor1u32(u32 color)
{
    skies_fifo_u32((unsigned int)(color));
}

static inline void GXTexCoord1x16(int index_wide)
{ u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    skies_fifo_u16((unsigned short)(index));
}

static inline void GXTexCoord2s16(int s_wide, int t_wide)
{ s16 s = (s16)s_wide; s16 t = (s16)t_wide; /* skies: narrowed on entry, as on PowerPC */
    skies_fifo_u16((short)(s));
    skies_fifo_u16((short)(t));
}

static inline void GXTexCoord2u16(int s_wide, int t_wide)
{ u16 s = (u16)s_wide; u16 t = (u16)t_wide; /* skies: narrowed on entry, as on PowerPC */
    skies_fifo_u16((unsigned short)(s));
    skies_fifo_u16((unsigned short)(t));
}

/* --- 0x802A2394: direct-position strips: each stream index selects a Vec3 that is written to the FIFO --- */

/* Direct-position strips: each stream index selects a Vec3 that is written to the FIFO. */
void strips_direct_vec3(s16 *stream, const Vec3f *positions, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    s16 index;
    const Vec3f *position;
    f32 x, y, z;

    cull = (u32)-1;
    vertex_desc_set_position(1);
    fn_8024D294(0, 9, 1, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            index = *stream++;
            stream += extra;
            position = &positions[index];
            x = position->x;
            y = position->y;
            z = position->z;
            GXPosition3f32(x, y, z);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A24CC: direct-position strips: each stream index selects a 16-byte position record that is written to the FIFO --- */

/* 16-byte position record; the fourth word is not read here. */

/* Direct-position strips: each stream index selects a 16-byte position record that is written to the FIFO. */
void strips_direct_16_byte_positions(s16 *stream, const PosVertex16 *positions, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    s16 index;
    const PosVertex16 *position;
    f32 x, y, z;

    cull = (u32)-1;
    vertex_desc_set_position(1);
    fn_8024D294(0, 9, 1, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            index = *stream++;
            stream += extra;
            position = &positions[index];
            x = position->x;
            y = position->y;
            z = position->z;
            GXPosition3f32(x, y, z);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A2604: direct strips over 16-byte records: position with the position sent again as the normal --- */

/* Direct position+normal strips over 16-byte records; the position is also sent as the normal.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_selfnormal_16: direct strips over 16-byte records: position with the position sent again as the normal.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal in 16-byte records; each stream index selects a record
 *   whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_selfnormal_16(s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosVertex16 *v;

    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                GXPosition3f32(x, y, z);
                GXNormal3f32(x, y, z);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A2770: direct strips over 16-byte records: position with two texture coordinate pairs unpacked from the bytes of the record's last word --- */

/* Direct position+two-texcoord strips over 16-byte records; the packed texcoord
 * word supplies one byte per s16 component (s8.8 fixed point).
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_packed_uv_16: direct strips over 16-byte records: position with two texture coordinate pairs unpacked from the bytes of the record's last word.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with two
 *   texture coordinate pairs unpacked from the bytes of the record's last word in 16-byte
 *   records; each stream index selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_packed_uv_16(s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosVertex16 *v;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                u32 texcoords = v->texcoords;
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                GXPosition3f32(x, y, z);
                GXTexCoord2s16((texcoords >> 8) & 0xFF, (texcoords >> 16) & 0xFF);
                GXTexCoord2s16(texcoords >> 24, texcoords & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A292C: direct strips over 16-byte records: position with a colour --- */

/* Direct position+colour strips over 16-byte records.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_colour_16: direct strips over 16-byte records: position with a colour.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a colour
 *   in 16-byte records; each stream index selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_colour_16(s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosVertex16 *v;

    cull = (u32)-1;
    vertex_desc_set_position_colour(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                u32 color = v->color;
                GXPosition3f32(x, y, z);
                GXColor1u32(color);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A2A8C: direct strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word --- */

/* Direct position+normal+two-texcoord strips over 16-byte records; the position
 * is also sent as the normal.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_selfnormal_packed_uv_16: direct strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal, two texture coordinate pairs unpacked from the bytes of
 *   the record's last word in 16-byte records; each stream index selects a record whose values
 *   are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_selfnormal_packed_uv_16(s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosVertex16 *v;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(10, 1);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                u32 texcoords = v->texcoords;
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                GXPosition3f32(x, y, z);
                GXNormal3f32(x, y, z);
                GXTexCoord2s16((texcoords >> 8) & 0xFF, (texcoords >> 16) & 0xFF);
                GXTexCoord2s16(texcoords >> 24, texcoords & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A2C84: direct strips over 16-byte records: position with the position sent again as the normal, a colour --- */

/* Direct position+normal+colour strips over 16-byte records; the position is
 * also sent as the normal.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_selfnormal_colour_16: direct strips over 16-byte records: position with the position sent again as the normal, a colour.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal, a colour in 16-byte records; each stream index selects a
 *   record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_selfnormal_colour_16(s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosVertex16 *v;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour(1, 1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                u32 color = v->color;
                GXPosition3f32(x, y, z);
                GXNormal3f32(x, y, z);
                GXColor1u32(color);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A2E18: direct strips over 12-byte records: position with the position sent again as the normal --- */

/* Direct position+normal strips over packed 12-byte positions; the position is
 * also sent as the normal.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_selfnormal_12: direct strips over 12-byte records: position with the position sent again as the normal.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal in 12-byte records; each stream index selects a record
 *   whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_selfnormal_12(s16 *stream, const Vec3f *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const Vec3f *v;

    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                GXPosition3f32(x, y, z);
                GXNormal3f32(x, y, z);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A2F84: direct strips over 24-byte records: position with a normal --- */

/* Direct position+normal strips over 24-byte records.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_normal_24: direct strips over 24-byte records: position with a normal.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal
 *   in 24-byte records; each stream index selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_24(s16 *stream, const PosNrmVertex24 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosNrmVertex24 *v;

    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A30FC: direct strips over 28-byte records: position with a normal --- */

/* Direct position+normal strips over 28-byte records (the colour word is skipped).
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_normal_28: direct strips over 28-byte records: position with a normal.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal
 *   in 28-byte records; each stream index selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_28(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosNrmVertex28 *v;

    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A3274: direct strips over 28-byte records: position with a normal (second copy) --- */

/* Direct position+normal strips over 28-byte records (the colour word is skipped).
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_normal_28_second: direct strips over 28-byte records: position with a normal (second copy).
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal
 *   in 28-byte records; each stream index selects a record whose values are written to the FIFO.
 *   The same code as strips_direct_normal_28.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_28_second(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosNrmVertex28 *v;

    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A33EC: direct strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word --- */

/* Direct position+normal+two-texcoord strips over 28-byte records; the packed
 * texcoord word supplies one byte per s16 component (s8.8 fixed point).
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_normal_packed_uv_28: direct strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   two texture coordinate pairs unpacked from the bytes of the record's last word in 28-byte
 *   records; each stream index selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_packed_uv_28(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosNrmVertex28 *v;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(10, 1);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                u32 texcoords = v->texcoords;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
                GXTexCoord2s16((texcoords >> 8) & 0xFF, (texcoords >> 16) & 0xFF);
                GXTexCoord2s16(texcoords >> 24, texcoords & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A35F0: direct strips over 28-byte records: position with a normal, a colour --- */

/* Direct position+normal+colour strips over 28-byte records.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_normal_colour_28: direct strips over 28-byte records: position with a normal, a colour.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a colour in 28-byte records; each stream index selects a record whose values are written to
 *   the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_colour_28(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosNrmVertex28 *v;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour(1, 1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[(u16)*stream++]; /* skies: signed in retail; --rocks numbers past 32,767 (rocks.c), the game never does */
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                u32 color = v->color;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
                GXColor1u32(color);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A3790: direct strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word (second copy) --- */

/* Direct position+normal+two-texcoord strips over 28-byte records; the packed
 * texcoord word supplies one byte per s16 component (s8.8 fixed point).
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_normal_packed_uv_28_second: direct strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word (second copy).
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   two texture coordinate pairs unpacked from the bytes of the record's last word in 28-byte
 *   records; each stream index selects a record whose values are written to the FIFO. The same
 *   code as strips_direct_normal_packed_uv_28.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_packed_uv_28_second(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosNrmVertex28 *v;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(10, 1);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                u32 texcoords = v->texcoords;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
                GXTexCoord2s16((texcoords >> 8) & 0xFF, (texcoords >> 16) & 0xFF);
                GXTexCoord2s16(texcoords >> 24, texcoords & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A3994: direct strips over 28-byte records: position with a normal, a colour (second copy) --- */

/* Direct position+normal+colour strips over 28-byte records.
 * `header` packs the strip count (low 14 bits) and the number of extra
 * halfwords after each vertex index (bits 14-15); a negative strip length
 * (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_normal_colour_28_second: direct strips over 28-byte records: position with a normal, a colour (second copy).
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a colour in 28-byte records; each stream index selects a record whose values are written to
 *   the FIFO. The same code as strips_direct_normal_colour_28.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_colour_28_second(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u32 cull;
    s32 extra;
    const PosNrmVertex28 *v;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour(1, 1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                u32 color = v->color;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
                GXColor1u32(color);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A3B34: direct strips over 12-byte records: position with a texture coordinate pair read from the strip stream itself --- */

/* Direct-position strips over 12-byte positions, each vertex followed in the
 * stream by an s16 texcoord pair that GX reads as indexed TEX0 data: the TEX0
 * array starts one halfword after each strip's count with a 6-byte stride, and
 * the running index 0, 1, 2... selects the pair. `scale` picks the texcoord
 * format: 65.0 uses vertex format 2 (8 fractional bits), anything else format 3
 * (10 fractional bits). `header` packs the strip count (low 14 bits) and the
 * number of extra halfwords after each entry (bits 14-15); a negative strip
 * length (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_stream_uv_12: direct strips over 12-byte records: position with a texture coordinate pair read from the strip stream itself.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a texture
 *   coordinate pair read from the strip stream itself in 12-byte records; each stream index
 *   selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_stream_uv_12(f32 scale, s16 *stream, const Vec3f *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    s32 extra;
    const Vec3f *v;
    u16 texcoord;

    cull = (u32)-1;
    vertex_desc_set_position_uv(1, 3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (scale == 65.0f) {
        format = 2;
        fn_8024D294(2, 9, 1, 4, 0);
        fn_8024D294(2, 13, 1, 3, 8);
    } else {
        format = 3;
        fn_8024D294(3, 9, 1, 4, 0);
        fn_8024D294(3, 13, 1, 3, 10);
    }
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        texcoord = 0;
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                GXPosition3f32(x, y, z);
                GXTexCoord1x16(texcoord);
            }
            texcoord++;
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A3D08: direct strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself --- */

/* Direct-position strips over 16-byte records (the colour word is not sent), each vertex followed in the
 * stream by an s16 texcoord pair that GX reads as indexed TEX0 data: the TEX0
 * array starts one halfword after each strip's count with a 6-byte stride, and
 * the running index 0, 1, 2... selects the pair. `scale` picks the texcoord
 * format: 65.0 uses vertex format 2 (8 fractional bits), anything else format 3
 * (10 fractional bits). `header` packs the strip count (low 14 bits) and the
 * number of extra halfwords after each entry (bits 14-15); a negative strip
 * length (reversed winding) takes its cull mode from the first table. */
/*
 * strips_direct_stream_uv_16: direct strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a texture
 *   coordinate pair read from the strip stream itself in 16-byte records; each stream index
 *   selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_stream_uv_16(f32 scale, s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    s32 extra;
    const PosVertex16 *v;
    u16 texcoord;

    cull = (u32)-1;
    vertex_desc_set_position_uv(1, 3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (scale == 65.0f) {
        format = 2;
        fn_8024D294(2, 9, 1, 4, 0);
        fn_8024D294(2, 13, 1, 3, 8);
    } else {
        format = 3;
        fn_8024D294(3, 9, 1, 4, 0);
        fn_8024D294(3, 13, 1, 3, 10);
    }
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        texcoord = 0;
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                GXPosition3f32(x, y, z);
                GXTexCoord1x16(texcoord);
            }
            texcoord++;
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A3EDC: direct strips over 16-byte vectors with two skipped index slots per vertex --- */

/* Direct strips over 16-byte vectors with two skipped index slots per vertex. */
void strips_direct_16_byte_skipping(s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    const PosVertex16 *vertex;
    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0,9,1,4,0);
    fn_8024D294(0,10,0,4,0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98,0,count);
        do {
            vertex = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = vertex->x;
                f32 y = vertex->y;
                f32 z = vertex->z;
                GXPosition3f32(x, y, z);
                GXNormal3f32(x, y, z);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A404C: direct strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself, a colour --- */

/* One retail translation unit: strips_direct_stream_uv_colour_16 and strips_direct_counted_uv_colour_16 both compare the
 * strip format selector against the same pooled 65.0f literal (lbl_8034D398),
 * so they are recovered together. */

/* Direct position strips with an embedded 16-bit texcoord-0 index stream and
 * two direct s16 texcoord pairs unpacked from each vertex's packed byte word. */
/*
 * strips_direct_stream_uv_colour_16: direct strips over 16-byte records: position with a texture coordinate pair read from the strip stream itself, a colour.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a texture
 *   coordinate pair read from the strip stream itself, a colour in 16-byte records; each stream
 *   index selects a record whose values are written to the FIFO. Selects by type: type 65 sends
 *   the packed texture coordinates as well, the other layout sends the colour.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables); a leading type selects between two layouts.
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_stream_uv_colour_16(f32 type, s16 *stream, PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    s32 index;
    PosVertex16 *v;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(13, 3);
    fn_8024CD94(14, 1);
    fn_8024CD94(15, 1);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (type == 65.0f) {
        format = 4;
        fn_8024D294(4, 9, 1, 4, 0);
        fn_8024D294(4, 13, 1, 3, 8);
        fn_8024D294(4, 14, 1, 3, 8);
        fn_8024D294(4, 15, 1, 3, 8);
    } else {
        format = 5;
        fn_8024D294(5, 9, 1, 4, 0);
        fn_8024D294(5, 13, 1, 3, 10);
        fn_8024D294(5, 14, 1, 3, 8);
        fn_8024D294(5, 15, 1, 3, 8);
    }
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        index = 0;
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            {
                u32 packed = v->color;
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                GXPosition3f32(x, y, z);
                GXTexCoord1x16(index);
                index++;
                GXTexCoord2s16((packed >> 8) & 0xFF, (packed >> 16) & 0xFF);
                GXTexCoord2s16(packed >> 24, packed & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A42DC: direct strips over 16-byte records: position and colour, with a texture coordinate index that counts up within each strip --- */

/*
 * strips_direct_counted_uv_colour_16: direct strips over 16-byte records: position and colour, with a texture coordinate index that counts up within each strip.
 *
 * Game: draws triangle strips in direct mode from records of three floats and a colour. A negative
 *   strip count flips the culling side; the texture coordinate index starts at 0 in each strip
 *   and counts up; type 65.0 selects vertex format 2, anything else format 3. The header packs
 *   the strip count (low 14 bits) and the extra halfwords per vertex (bits 14 and 15). Strip
 *   counts must not be zero.
 * In: the type, the strip stream, the vertices, the header, the mode.
 * Out: none.
 * Side effects: sets the vertex description and formats; draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void strips_direct_counted_uv_colour_16(f32 type, s16 *stream, PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    PosVertex16 *vertex;
    u16 index;

    cull = (u32)-1;
    vertex_desc_set_position_colour_uv(1, 1, 3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (type == 65.0f) {
        format = 2;
        fn_8024D294(2, 9, 1, 4, 0);
        fn_8024D294(2, 11, 1, 5, 0);
        fn_8024D294(2, 13, 1, 3, 8);
    } else {
        format = 3;
        fn_8024D294(3, 9, 1, 4, 0);
        fn_8024D294(3, 11, 1, 5, 0);
        fn_8024D294(3, 13, 1, 3, 10);
    }
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        index = 0;
        do {
            vertex = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = vertex->x;
                f32 y = vertex->y;
                f32 z = vertex->z;
                u32 color = vertex->color;
                GXPosition3f32(x, y, z);
                GXColor1u32(color);
                GXTexCoord1x16(index);
            }
            index++;
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A44F0: direct strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex --- */

/* Direct-mode strips of 16-byte vertices; the position doubles as the
 * normal, followed by two byte-packed texture coordinates. */
/*
 * strips_direct_selfnormal_packed_uv_16_skipping: direct strips over 16-byte records: position with the position sent again as the normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal, two texture coordinate pairs unpacked from the bytes of
 *   the record's last word in 16-byte records; each stream index selects a record whose values
 *   are written to the FIFO. Each vertex takes the first of three index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_selfnormal_packed_uv_16_skipping(s16 *stream, PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    PosVertex16 *vertex;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(10, 1);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            vertex = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = vertex->x;
                f32 y = vertex->y;
                f32 z = vertex->z;
                u32 texcoords = vertex->texcoords;
                GXPosition3f32(x, y, z);
                GXNormal3f32(x, y, z);
                GXTexCoord2u16((texcoords >> 8) & 0xFF, (texcoords >> 16) & 0xFF);
                GXTexCoord2u16(texcoords >> 24, texcoords & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A46EC: direct strips over 16-byte records: position with the position sent again as the normal, a colour, two skipped index slots per vertex --- */

/* Direct position+normal+colour strips over 16-byte coloured vertices; the
 * position is sent again as the normal. Each vertex takes the first of the
 * stream's three index slots and skips the other two plus `extra`. */
/*
 * strips_direct_selfnormal_colour_16_skipping: direct strips over 16-byte records: position with the position sent again as the normal, a colour, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with the
 *   position sent again as the normal, a colour in 16-byte records; each stream index selects a
 *   record whose values are written to the FIFO. Each vertex takes the first of three index slots
 *   in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_selfnormal_colour_16_skipping(s16 *stream, const PosVertex16 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    const PosVertex16 *v;
    f32 x, y, z;
    u32 color;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour(1, 1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            x = v->x;
            y = v->y;
            z = v->z;
            color = v->color;
            GXPosition3f32(x, y, z);
            GXNormal3f32(x, y, z);
            GXColor1u32(color);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A4884: direct strips over 12-byte vectors with two skipped index slots per vertex --- */

/* Direct strips over 12-byte vectors with two skipped index slots per vertex. */
void strips_direct_12_byte_skipping(s16 *stream, const Vec3f *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    const Vec3f *vertex;
    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0,9,1,4,0);
    fn_8024D294(0,10,0,4,0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98,0,count);
        do {
            vertex = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = vertex->x;
                f32 y = vertex->y;
                f32 z = vertex->z;
                GXPosition3f32(x, y, z);
                GXNormal3f32(x, y, z);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A49F4: direct strips over 24-byte records: position with a normal, a texture coordinate pair read from the strip stream itself --- */

/*
 * strips_direct_normal_stream_uv_24: direct strips over 24-byte records: position with a normal, a texture coordinate pair read from the strip stream itself.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a texture coordinate pair read from the strip stream itself in 24-byte records; each stream
 *   index selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_stream_uv_24(f32 type, s16 *stream, PosNrmVertex24 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    PosNrmVertex24 *v;
    s32 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal_uv(1, 1, 3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (type == 65.0f) {
        format = 2;
        fn_8024D294(2, 9, 1, 4, 0);
        fn_8024D294(2, 10, 0, 4, 0);
        fn_8024D294(2, 13, 1, 3, 8);
    } else {
        format = 3;
        fn_8024D294(3, 9, 1, 4, 0);
        fn_8024D294(3, 10, 0, 4, 0);
        fn_8024D294(3, 13, 1, 3, 10);
    }
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        index = 0;
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
            }
            GXTexCoord1x16(index);
            index++;
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A4C20: direct strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself --- */

/*
 * strips_direct_normal_stream_uv_28: direct strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a texture coordinate pair read from the strip stream itself in 28-byte records; each stream
 *   index selects a record whose values are written to the FIFO.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_stream_uv_28(f32 type, s16 *stream, PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    PosNrmVertex28 *v;
    s32 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal_uv(1, 1, 3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (type == 65.0f) {
        format = 2;
        fn_8024D294(2, 9, 1, 4, 0);
        fn_8024D294(2, 10, 0, 4, 0);
        fn_8024D294(2, 13, 1, 3, 8);
    } else {
        format = 3;
        fn_8024D294(3, 9, 1, 4, 0);
        fn_8024D294(3, 10, 0, 4, 0);
        fn_8024D294(3, 13, 1, 3, 10);
    }
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        index = 0;
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
            }
            GXTexCoord1x16(index);
            index++;
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A4E4C: direct strips over 28-byte records: position with a normal, two skipped index slots per vertex --- */

/* Direct position+normal strips over 28-byte vertex records. Each vertex
 * takes the first of the stream's three index slots and skips the other two
 * plus `extra`. */
/*
 * strips_direct_normal_28_skipping: direct strips over 28-byte records: position with a normal, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal
 *   in 28-byte records; each stream index selects a record whose values are written to the FIFO.
 *   Each vertex takes the first of three index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_28_skipping(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;

    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            const PosNrmVertex28 *v = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A4FC8: direct strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself, a colour --- */

/* One retail translation unit: strips_direct_normal_stream_uv_colour_28 and strips_direct_normal_counted_uv_colour_28 both compare the
 * strip format selector against the same pooled 65.0f literal (lbl_8034D3B0),
 * so they are recovered together. */

/* Direct position/normal strips with an embedded 16-bit texcoord-0 index
 * stream and two direct s16 texcoord pairs unpacked from each vertex's packed
 * byte word. */
/*
 * strips_direct_normal_stream_uv_colour_28: direct strips over 28-byte records: position with a normal, a texture coordinate pair read from the strip stream itself, a colour.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a texture coordinate pair read from the strip stream itself, a colour in 28-byte records;
 *   each stream index selects a record whose values are written to the FIFO. Selects by type:
 *   type 65 sends the packed texture coordinates as well, the other layout sends the colour.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables); a leading type selects between two layouts.
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_stream_uv_colour_28(f32 type, s16 *stream, PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    PosNrmVertex28 *v;
    s32 index;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(10, 1);
    fn_8024CD94(13, 3);
    fn_8024CD94(14, 1);
    fn_8024CD94(15, 1);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (type == 65.0f) {
        format = 4;
        fn_8024D294(4, 9, 1, 4, 0);
        fn_8024D294(4, 10, 0, 4, 0);
        fn_8024D294(4, 13, 1, 3, 8);
        fn_8024D294(4, 14, 1, 3, 8);
        fn_8024D294(4, 15, 1, 3, 8);
    } else {
        format = 5;
        fn_8024D294(5, 9, 1, 4, 0);
        fn_8024D294(5, 10, 0, 4, 0);
        fn_8024D294(5, 13, 1, 3, 10);
        fn_8024D294(5, 14, 1, 3, 8);
        fn_8024D294(5, 15, 1, 3, 8);
    }
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        index = 0;
        do {
            v = &vertices[(u16)*stream++]; /* skies: signed in retail; --rocks numbers past 32,767 (rocks.c), the game never does */
            stream += extra + 2;
            {
                u32 packed = v->color;
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
                GXTexCoord1x16(index);
                index++;
                GXTexCoord2s16((packed >> 8) & 0xFF, (packed >> 16) & 0xFF);
                GXTexCoord2s16(packed >> 24, packed & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A52C4: direct strips over 28-byte records: position, normal and colour, with a texture coordinate index that counts up within each strip --- */

/*
 * strips_direct_normal_counted_uv_colour_28: direct strips over 28-byte records: position, normal and colour, with a texture coordinate index that counts up within each strip.
 *
 * Game: as strips_direct_counted_uv_colour_16 with a normal in each record.
 * In: the type, the strip stream, the vertices, the header, the mode.
 * Out: none.
 * Side effects: sets the vertex description and formats; draws.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void strips_direct_normal_counted_uv_colour_28(f32 type, s16 *stream, PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u8 format;
    u32 cull;
    PosNrmVertex28 *v;
    s32 index;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour_uv(1, 1, 1, 3);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    if (type == 65.0f) {
        format = 2;
        fn_8024D294(2, 9, 1, 4, 0);
        fn_8024D294(2, 10, 0, 4, 0);
        fn_8024D294(2, 11, 1, 5, 0);
        fn_8024D294(2, 13, 1, 3, 8);
    } else {
        format = 3;
        fn_8024D294(3, 9, 1, 4, 0);
        fn_8024D294(3, 10, 0, 4, 0);
        fn_8024D294(3, 11, 1, 5, 0);
        fn_8024D294(3, 13, 1, 3, 10);
    }
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024DA00(13, stream + 1, 6);
        fn_8024E478(0x98, format, count);
        index = 0;
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                u32 colour = v->color;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
                GXColor1u32(colour);
            }
            GXTexCoord1x16(index);
            index++;
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A5530: direct strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex --- */

/* Direct-mode strips of 28-byte vertices (position, normal and two
 * byte-packed texture coordinates); nonzero counts required. */
/*
 * strips_direct_normal_packed_uv_28_skipping: direct strips over 28-byte records: position with a normal, two texture coordinate pairs unpacked from the bytes of the record's last word, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   two texture coordinate pairs unpacked from the bytes of the record's last word in 28-byte
 *   records; each stream index selects a record whose values are written to the FIFO. Each vertex
 *   takes the first of three index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_packed_uv_28_skipping(s16 *stream, PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    PosNrmVertex28 *vertex;

    cull = (u32)-1;
    fn_8024D25C();
    fn_8024CD94(9, 1);
    fn_8024CD94(10, 1);
    fn_8024CD94(13, 1);
    fn_8024CD94(14, 1);
    fn_8024D294(4, 9, 1, 4, 0);
    fn_8024D294(4, 10, 0, 4, 0);
    fn_8024D294(4, 13, 1, 3, 8);
    fn_8024D294(4, 14, 1, 3, 8);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 4, count);
        do {
            vertex = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = vertex->x;
                f32 y = vertex->y;
                f32 z = vertex->z;
                f32 nx = vertex->nx;
                f32 ny = vertex->ny;
                f32 nz = vertex->nz;
                u32 texcoords = vertex->texcoords;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
                GXTexCoord2u16((texcoords >> 8) & 0xFF, (texcoords >> 16) & 0xFF);
                GXTexCoord2u16(texcoords >> 24, texcoords & 0xFF);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A5738: direct strips over 28-byte records: position with a normal, a colour, two skipped index slots per vertex --- */

/* Direct position+normal+colour strips over 28-byte lit vertex records.
 * Each vertex takes the first of the stream's three index slots and skips
 * the other two plus `extra`. */
/*
 * strips_direct_normal_colour_28_skipping: direct strips over 28-byte records: position with a normal, a colour, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal,
 *   a colour in 28-byte records; each stream index selects a record whose values are written to
 *   the FIFO. Each vertex takes the first of three index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_colour_28_skipping(s16 *stream, const PosNrmVertex28 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;
    const PosNrmVertex28 *v;
    f32 x, y, z;
    f32 nx, ny, nz;
    u32 color;

    cull = (u32)-1;
    vertex_desc_set_position_normal_colour(1, 1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    fn_8024D294(0, 11, 1, 5, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            v = &vertices[*stream++];
            stream += extra + 2;
            x = v->x;
            y = v->y;
            z = v->z;
            nx = v->nx;
            ny = v->ny;
            nz = v->nz;
            color = v->color;
            GXPosition3f32(x, y, z);
            GXNormal3f32(nx, ny, nz);
            GXColor1u32(color);
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}

/* --- 0x802A58DC: direct strips over 24-byte records: position with a normal, two skipped index slots per vertex --- */

/* Direct position+normal strips over 24-byte vertex records. Each vertex
 * takes the first of the stream's three index slots and skips the other two
 * plus `extra`. */
/*
 * strips_direct_normal_24_skipping: direct strips over 24-byte records: position with a normal, two skipped index slots per vertex.
 *
 * Game: one of the model chunk walkers' strip submitters, for vertices of position with a normal
 *   in 24-byte records; each stream index selects a record whose values are written to the FIFO.
 *   Each vertex takes the first of three index slots in the stream.
 * In: stream (strip lengths and indices; a negative length is a strip with reversed winding),
 *   vertices, header (the strip count in the low 14 bits, extra halfwords per vertex in bits 14
 *   and 15), mode (the row of the cull tables).
 * Out: none.
 * Side effects: sets the vertex description, the cull mode per strip, and draws; adds the vertex
 *   count to frame_vertex_count.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the GX
 *   calls are identified by their arguments
 */
void strips_direct_normal_24_skipping(s16 *stream, const PosNrmVertex24 *vertices, s32 header, s32 mode)
{
    s32 extra;
    s32 count;
    u32 total;
    u32 cull;

    cull = (u32)-1;
    vertex_desc_set_position_normal(1, 1);
    fn_8024D294(0, 9, 1, 4, 0);
    fn_8024D294(0, 10, 0, 4, 0);
    extra = (header >> 14) & 3;
    header &= 0x3FFF;
    total = 0;
    do {
        count = *stream++;
        if (count < 0) {
            count = -count;
            if (cull != strip_cull_modes_reversed[mode][chunk_draw_layer]) {
                cull = strip_cull_modes_reversed[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        } else {
            if (cull != strip_cull_modes[mode][chunk_draw_layer]) {
                cull = strip_cull_modes[mode][chunk_draw_layer];
                fn_8024E6DC(cull);
            }
        }
        total += count;
        fn_8024E478(0x98, 0, count);
        do {
            const PosNrmVertex24 *v = &vertices[*stream++];
            stream += extra + 2;
            {
                f32 x = v->x;
                f32 y = v->y;
                f32 z = v->z;
                f32 nx = v->nx;
                f32 ny = v->ny;
                f32 nz = v->nz;
                GXPosition3f32(x, y, z);
                GXNormal3f32(nx, ny, nz);
            }
        } while (--count != 0);
    } while (--header != 0);
    frame_vertex_count += total;
}
