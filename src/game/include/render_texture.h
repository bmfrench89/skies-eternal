/*
 * The texture cache's records (engine/render/texture.c keeps the cache; material.c
 * binds from it while a model is drawn), at their retail layout: lists and name
 * records come from model files, and the cache's tables are allocated and indexed at
 * retail sizes, so the addresses in them are guest addresses (decision 0008).
 */

#ifndef SKIES_RENDER_TEXTURE_H
#define SKIES_RENDER_TEXTURE_H

#include "guest.h"

/* One entry of a texture list. */
typedef struct TextureName {
    GuestPtr name_00;     /* the file name */
    unsigned int flags_04;         /* 0x200000 bound; 0x10000 shares the previous entry's image; 0x800000 and
                             0x1000000 say what record_08 holds before it is bound */
    GuestPtr record_08;   /* bound: the cache record. Before: a key, with a palette in its top six bits */
} TextureName;

typedef struct TextureList {
    GuestPtr names_00;
    unsigned int count_04;
} TextureList;

typedef struct GXTexObj {
    unsigned int words[8];
} GXTexObj;

typedef struct GXTlutObj {
    unsigned int words[3];
} GXTlutObj;

/* An image: what render_texture_format_and_size works out from a texture's header, its texels, and the
 * hardware's texture object for them. */
typedef struct TextureImage {
    unsigned int format_00;
    unsigned int field_04;
    unsigned int palette_format_08;
    unsigned int width_0C;
    unsigned int height_10;
    unsigned int size_14;          /* bytes of texels */
    unsigned int flags_18;
    GuestPtr data_1C;     /* the texels, after the palette when flags_18 has 0x40000000 */
    GXTexObj object_20;
} TextureImage;

/* A slot of the cache: one image. key_00 is 0xFFFFFFFF when the slot is free. */
typedef struct TextureSlot {
    unsigned int key_00;
    TextureImage image_04;
    unsigned int references_44;
} TextureSlot;

/* A record of the cache: one image drawn with one palette. slot_0C is 0 when it is free. */
typedef struct TextureRecord {
    unsigned int size_code_00;     /* the width and height as three-bit codes */
    unsigned int control_04;       /* the packed hardware word */
    unsigned int palette_08;       /* 0xFFFFFFFF when the format has none */
    GuestPtr slot_0C;
    unsigned int references_10;
    unsigned int field_14;
} TextureRecord;

/* The header of a texture file's image chunk. */
typedef struct TextureHeader {
    unsigned int format_00;
    unsigned short width_04;
    unsigned short height_06;
} TextureHeader;

typedef struct TextureDescriptor {
    GuestPtr image;
    signed int format;
    char pad_8[0x8];
    signed int width;
    signed int height;
} TextureDescriptor;

/* Why the last texture call failed: the list entry, the key and a code. */
typedef struct TextureError {
    signed int index_00;
    unsigned int key_04;
    signed int error_08;
    signed int field_0C;
    signed int field_10;
} TextureError;

#endif
