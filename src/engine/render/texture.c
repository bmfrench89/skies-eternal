/*
 * texture: the texture cache.
 *
 * A model names its textures in a texture list: 12-byte name records, each of which,
 * once bound, points at a cache record. A cache record (0x18 bytes, the table at
 * texture_record_table) is one use of an image: the image's slot, the palette it is drawn
 * with, and the hardware words packed for it. A slot (0x48 bytes, the table at
 * texture_slot_table) is the image itself, keyed by its global index, shared by every record
 * that draws it and counted. Loading a texture file looks its key up, takes a free
 * record and slot when it is new, allocates the image and copies the texels in;
 * releasing a list drops the counts and frees what reaches zero.
 *
 * All three are retail-layout objects in guest memory: their links are guest addresses.
 *
 * The last functions (from 0x802994B0) are the image itself: allocating it, copying
 * texels in and out, and render_texture_init_gx_object, which makes the hardware's texture object from it
 * with the current filter and wrap modes and loads it into a texture map.
 *
 * The functions are in retail address order (0x80297558 to 0x802990BC, then 0x802994B0
 * to 0x8029976C) and still carry
 * their address names. A comment that begins "Override for" says what the port changed
 * from the decomp's source.
 */

#include "guest.h"
#include "texture_data.h"
#include "render_texture.h"
#include "render_state.h"
#include "scene_hooks.h"

typedef signed int s32;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;
typedef signed char s8;

/* A texture object loaded into one of the eight texture maps. */
typedef struct TextureMapObject {
    u8 pad_00[0x20];
    u32 target_20;
} TextureMapObject;

_Static_assert(sizeof(TextureName) == 0xC, "texture name records are 12 bytes");
_Static_assert(sizeof(TextureList) == 8, "texture lists are 8 bytes");
_Static_assert(sizeof(TextureImage) == 0x40, "textures keep their retail size");
_Static_assert(sizeof(TextureSlot) == 0x48, "cache slots are 0x48 bytes");
_Static_assert(sizeof(TextureRecord) == 0x18, "cache records are 0x18 bytes");
_Static_assert(sizeof(TextureHeader) == 8, "the texture header is 8 bytes");
_Static_assert(sizeof(TextureDescriptor) == 0x18, "the descriptor's first 0x18 bytes keep their retail offsets");

/* The cache: its records and slots, how many of each, and how many slots are in use. */
extern TextureRecord *texture_record_table;
extern int texture_record_count;
extern TextureSlot *texture_slot_table;
extern int texture_slot_count;
extern int render_texture_live_count;
extern u32 texture_memory_at_setup;
extern TextureError texture_cache_error;
extern TextureMapObject texture_cache_regions[8];
extern const u8 upper_case_table[];  /* upper-case table */
extern void *texture_heap;            /* the heap images are allocated from */
extern unsigned char tlut_regions[];
extern u32 tlut_embedded_256_slot, tlut_embedded_16_slot, tlut_external_16_base, tlut_external_256_base;
extern s32 texture_palette_upload_on;

extern u32 fn_8024FBAC(u16 width, u16 height, u32 format, u32 mipmap, u32 max_lod);
extern void fn_80250744(TextureMapObject *record);
extern int fn_8025EF88(const u8 *left, const u8 *right);
extern char *fn_8025F0B0(char *dst, const char *src);
extern char *fn_8025F120(void *dst, const char *src);
extern void *block_copy_bytes(void *, const void *, u32);
extern void DCFlushRange(void *addr, u32 length);
extern void *heap_allocate_zeroed(int heap_index, u32 size);
extern void heap_free(int heap_index, void *ptr);
extern void fn_8024FDD0(void *, void *, u16, u16, u32, u32, u32, u8);
extern void fn_80250044(void *, void *, u16, u16, u32, u32, u32, u8, u32);
extern void fn_8025008C(void *, u32, u32, float, float, float, u8, u8, u32);
extern void fn_802504A4(void *, u32);
extern void fn_802504F8(void *, void *, u32, u16);
extern void fn_80250540(void *, u32);
extern u32 strlen(const char *string);

s32 render_texture_release_record(TextureRecord *record);
void render_texture_pack_hardware_words(TextureRecord *entry);
int render_texture_format_is_palettised(int value_wide);
void render_texture_clear_released_record(TextureRecord *state);
int render_texture_find_record_by_key_and_mode(u32 owner, u32 key);
int render_texture_take_free_record(TextureRecord **out_record, TextureSlot **out_slot);
int render_texture_find_record_by_key(u32 owner);
int render_texture_copy_whole_image(TextureImage *image, void *source);
int render_texture_copy_image_at_offset(TextureImage *image, void *source, u32 offset, u32 size);
int render_texture_build_new_record(TextureRecord *texture_record, TextureHeader *header);
s32 render_texture_acquire_record(u32 owner, u32 mode, int kind_wide, s32 *out_index);
void render_texture_clear_error(void);
void render_texture_release_all_slots(void);
void render_texture_install_slot_table(TextureSlot *slots, s32 count);
void render_texture_install_record_table(TextureRecord *records, s32 count);
int render_texture_report_allocation_failure(void);
int render_texture_copy_and_flush(void *destination, void *source, u32 size, int unused3);
int render_texture_allocate_image(void *unused0, u32 size, void **out);
int render_texture_copy_out(void *destination, TextureImage *image);
int render_texture_free_image(TextureImage *image);
s32 render_texture_replace_mip_level(TextureImage *state, const void *source, s32 divisor);
u32 render_texture_memory_in_use(u32 *bytes_out, u32 *count_out);
void render_texture_init_gx_object(TextureImage *texture, u32 unit);
typedef signed short s16;

/* --- 0x80297558: resolve a texture list entry that shares the previous entry's image, or take its cache key --- */

/*
 * Override for src/matching/fn_80297558.c (resolve a texture list entry that shares
 * the previous entry's image, or take its cache key): the list, its 12-byte name
 * records and the cache's 0x18-byte records keep their retail layout (the record
 * table is allocated and indexed at 0x18 bytes), so the records' resource words and
 * the cache record's slot word hold guest addresses (guest.h). The cache key travels
 * as a u32 (0xFFFFFFFF for none) instead of a void *, which every handler that calls
 * this unit (texture_list_load_gvr, texture_list_load_from_memory, texture_list_load_descriptor, texture_list_load_by_key) now passes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * An entry flagged 0x10000 (other than the first) shares the previous entry's image:
 * its mode is the resource word's top six bits, the key is the previous entry's slot
 * key, and it takes the cache record for that key and mode (render_texture_find_record_by_key_and_mode), bumping its
 * and its slot's references, or a new record (render_texture_take_free_record) on the same slot with
 * that mode, finalised by render_texture_pack_hardware_words; it returns 1 (or -1 when no record is free).
 * Otherwise it returns 0 with the key and mode the caller should use: flag 0x800000
 * gives the resource word itself and mode -1, flag 0x1000000 its low 26 bits and its
 * top six bits as the mode, and anything else no key (0xFFFFFFFF) with that mode.
 */

s32 render_texture_resolve_shared_entry(TextureList* table, u32 resource_index, u32* output,
                 u32* output_mode) {
    TextureName* records;
    TextureName* record;
    TextureRecord* previous;
    TextureRecord* entry;
    TextureSlot* object;
    s32 index;
    u32 flags;
    u32 value;

    records = HOST(table->names_00);
    record = &records[resource_index];
    flags = record->flags_04;

    if ((flags & 0x10000) && (resource_index != 0)) {
        value = record->record_08;
        *output_mode = value >> 26;
        previous = HOST(records[resource_index - 1].record_08);
        object = HOST(previous->slot_0C);
        *output = object->key_00;
        index = render_texture_find_record_by_key_and_mode(*output, *output_mode);

        if (index < 0) {
            if (render_texture_take_free_record(&entry, 0) < 0) {
                return -1;
            }
            record->record_08 = GUEST(entry);
            entry->palette_08 = *output_mode;
            entry->slot_0C = previous->slot_0C;
            entry->references_10 = 1;
            ((TextureSlot*)HOST(entry->slot_0C))->references_44++;
            entry->field_14 = previous->field_14;
            render_texture_pack_hardware_words(entry);
        } else {
            entry = texture_record_table + index;
            record->record_08 = GUEST(entry);
            ((TextureSlot*)HOST(entry->slot_0C))->references_44++;
            entry->references_10++;
        }
        return 1;
    }

    if (flags & 0x800000) {
        *output = record->record_08;
        *output_mode = -1;
    } else if (flags & 0x1000000) {
        *output = record->record_08 & 0x3FFFFFF;
        *output_mode = record->record_08 >> 26;
    } else {
        *output = 0xFFFFFFFF;
        *output_mode = record->record_08 >> 26;
    }
    return 0;
}

/* --- 0x802976F8: work out a texture's format flags and image size --- */

s32 render_texture_format_and_size(TextureImage *state, u32 width, u32 height, u32 flags) {
    u32 zero = 0;
    u32 format = 0;
    u32 packed;
    u32 level;
    u32 result;
    s32 bias;

    state->format_00 = flags & 0xFF;
    state->width_0C = width;
    state->height_10 = height;
    state->palette_format_08 = state->flags_18 = zero;

    if (flags & 0x100) {
        format |= 0x80000000;
    }
    if (flags & 0x200) {
        format |= 0x8000;
    }
    if (flags & 0x400) {
        format |= 0x1000000;
    }
    if (flags & 0x800) {
        format |= (u32)0x4000 << 16;
        if (flags & 0x1000) {
            state->palette_format_08 = 1;
        }
        if (flags & 0x2000) {
            state->palette_format_08 = 2;
        }
    }
    state->flags_18 = format;

    bias = 0;
    packed = state->flags_18;
    level = packed >> 31;
    if (packed & 0x40000000) {
        switch (state->format_00) {
        case 8:
            bias = 0x20;
            break;
        case 9:
            bias = 0x200;
            break;
        }
    }

    result = fn_8024FBAC((u16)state->width_0C, (u16)state->height_10,
                         state->format_00, level, 100);
    state->size_14 = result + bias;
    return 0;
}

/* --- 0x80297804: set up a texture and allocate its image --- */

/*
 * Override for src/matching/fn_80297804.c (set up a texture and allocate its image):
 * the texture in the cache slot keeps its retail layout (slots are allocated and
 * indexed at 0x48 bytes), so its image word at +0x1C holds a guest address (guest.h);
 * a host pointer would sit at +0x20, over the GX texture object. The allocation is
 * received in a host local and stored converted.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Fills the texture's header from the size and flags (render_texture_format_and_size), then allocates
 * its buffer size from the texture heap (render_texture_allocate_image); status 3 (no memory) is
 * reported through render_texture_report_allocation_failure. Returns the setup's or the allocation's status.
 */

s32 render_texture_setup_and_allocate(TextureImage *texture, u32 width, u32 height, u32 flags)
{
    s32 result;
    s32 error;
    void *data;

    error = result = render_texture_format_and_size(texture, width, height, flags);
    if (error != 0) {
        return result;
    }
    result = render_texture_allocate_image(0, texture->size_14, &data);
    texture->data_1C = GUEST(data);
    if (result == 3) {
        render_texture_report_allocation_failure();
    }
    return result;
}

/* --- 0x80297864: copy out the image of a texture of the current list --- */

/*
 * Override for src/matching/fn_80297864.c (copy out the image of a texture of the
 * current list): the current list is the host pointer render_texture_select_list keeps beside the
 * render state (texture_data.h), since callers build lists on the stack; the list,
 * its 12-byte name records and the cache's 0x18-byte records keep their retail
 * layout, so their pointer words hold guest addresses (guest.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Copies entry `index`'s image to `arg` (render_texture_copy_out). Returns 1, or -1 with the
 * index recorded in texture_cache_error.
 */

s32 render_texture_copy_image_out(s32 index, void *arg)
{
    TextureName *entry;
    TextureRecord *item;
    s32 result;

    entry = (TextureName *)HOST(((TextureList *)skies_texture_list)->names_00) + index;
    item = HOST(entry->record_08);
    render_texture_clear_error();
    result = render_texture_copy_out(arg, &((TextureSlot *)HOST(item->slot_0C))->image_04) ? -1 : 1;
    if (result < 0) {
        texture_cache_error.index_00 = index;
    }
    return result;
}

/* --- 0x802978F4: release every bound entry of a texture list --- */

/*
 * Override for src/matching/fn_802978F4.c (release every bound entry of a texture
 * list): the 8-byte list and its 12-byte name records keep their retail layout
 * (lists live in model files and retail-layout records and are indexed at 0xC), so
 * the list's entry word and the names' record words hold guest addresses (guest.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Each entry with the bound flag 0x200000 has its cache record released
 * (render_texture_release_record) and its flag and record word cleared; the first failure records its
 * index in texture_cache_error and makes the result -1. Returns 1 otherwise.
 */

/*
 * render_texture_release_list: releases every bound entry of a texture list.
 *
 * Game: frees the loaded textures a model's texture list holds (bound flag 0x200000), as
 *   the scene or effect that owns them goes away (inferred from the release).
 * In: table, a Ninja texture list at retail layout ({entries, count}, 12-byte name
 *   records, each +0x08 word the guest address of a cache record).
 * Out: 1, or -1 when a release fails (the first failing index goes to texture_cache_error).
 * Side effects: releases each cache record (render_texture_release_record), clears its flag and record word.
 * Confirmed: read from code; named as one of the three texture-list callees whose list
 *   must be retail layout, after the crashes in texture_slot_sample_grid and texture_slot_compare_lists (PR #45;
 *   the development notes "A Ninja texture list keeps retail layout wherever it goes").
 */
s32 render_texture_release_list(TextureList *table) {
    u32 i;
    s32 result = 1;
    TextureName *entries = HOST(table->names_00);

    for (i = 0; i < table->count_04; i++) {
        if ((entries[i].flags_04 & 0x00200000) != 0) {
            if (render_texture_release_record(HOST(entries[i].record_08)) < 0) {
                if (result != -1) {
                    result = -1;
                    texture_cache_error.index_00 = i;
                }
            }
            entries[i].flags_04 &= ~0x00200000U;
            entries[i].record_08 = 0;
        }
    }
    return result;
}

/* --- 0x802979B8: release every slot and reset the cache --- */

void render_texture_release_all_slots(void) {
    int i;
    TextureSlot *slot;
    TextureRecord *record;

    if (skies_scene_live != 0) {
        skies_scene_texture_released(); /* port: what waits to be drawn may use them (decision 0054) */
    }
    slot = texture_slot_table;
    for (i = 0; i < texture_slot_count; i++, slot++) {
        if (slot->key_00 != 0xFFFFFFFFU) {
            render_texture_free_image(&slot->image_04);
        }
        slot->key_00 = 0xFFFFFFFFU;
        slot->image_04.format_00 = 0;
        slot->image_04.field_04 = 0;
        slot->image_04.palette_format_08 = 0;
        slot->image_04.width_0C = 0;
        slot->image_04.height_10 = 0;
        slot->image_04.size_14 = 0;
        slot->image_04.flags_18 = 0;
        slot->image_04.data_1C = 0;
    }

    record = texture_record_table;
    for (i = 0; i < texture_record_count; i++, record++) {
        record->palette_08 = 0xFFFFFFFFU;
        record->size_code_00 = 0;
        record->control_04 = 0;
        record->slot_0C = 0;
        record->references_10 = 0;
        record->field_14 = 0;
    }

    render_texture_live_count = 0;
    render_state_current.current_48 = -1;
}

/* --- 0x80297AC0: release one texture cache record --- */

/*
 * Override for src/matching/fn_80297AC0.c (release one texture cache record): the
 * cache's 0x18-byte records keep their retail layout (the table is allocated and
 * indexed at 0x18 bytes), so a record's slot word holds a guest address (guest.h).
 * The render state render_state_current keeps its retail layout (config/data_layouts.json),
 * so the bound texture key at +0x48 is the word after the texture list slot.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Returns -1 for a record without a slot. Otherwise drops the record's references and
 * the slot's (+0x44); when the slot's reach zero its image is freed (render_texture_free_image) and
 * the bound texture key in the render state is invalidated. The record and slot are
 * then cleared if unreferenced (render_texture_clear_released_record). Returns 1.
 */

s32 render_texture_release_record(TextureRecord *record)
{
    TextureSlot *object;

    if (record->slot_0C == 0) {
        return -1;
    }

    if (skies_scene_live != 0) {
        skies_scene_texture_released(); /* port: what waits to be drawn may use it (decision 0054) */
    }

    if ((s32)record->references_10 > 0) {
        record->references_10--;
    }

    object = HOST(record->slot_0C);
    if ((s32)object->references_44 > 0) {
        object->references_44--;
        if (object->references_44 == 0) {
            render_texture_free_image(&object->image_04);
            render_state_current.current_48 = -1;
        }
    }

    render_texture_clear_released_record(record);
    return 1;
}

/* --- 0x80297B5C: release the texture cached under a key --- */

/*
 * Override for src/matching/fn_80297B5C.c (release the texture cached under a key):
 * the key arrives as a u32 (a texture id) instead of a void *, and the error block
 * texture_cache_error keeps its retail layout (config/data_layouts.json), where the failing
 * key is the 4-byte word at +0x4 between the index and the error code that the other
 * units write as s32s.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Clears the error block (render_texture_clear_error), finds the key's record (render_texture_find_record_by_key) and
 * releases it (render_texture_release_record). Without a record it stores the key and error 1 and
 * returns -1; a failed release stores the key. Returns the release's result.
 */

s32 render_texture_release_by_key(u32 owner)
{
    s32 result;

    render_texture_clear_error();
    result = render_texture_find_record_by_key(owner);
    if (result < 0) {
        texture_cache_error.key_04 = owner;
        texture_cache_error.error_08 = 1;
        return -1;
    }

    result = render_texture_release_record(&texture_record_table[result]);
    if (result < 0) {
        texture_cache_error.key_04 = owner;
    }
    return result;
}

/* --- 0x80297BD8: upload new texels into a texture of the current list --- */

/*
 * Override for src/matching/fn_80297BD8.c (upload new texels into a texture of the
 * current list): the current list is the host pointer render_texture_select_list keeps beside the
 * render state (texture_data.h), since callers build lists on the stack; the list,
 * its 12-byte name records and the cache's 0x18-byte records keep their retail
 * layout, so their pointer words hold guest addresses (guest.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Resolves entry `index` of the current list to its cache slot. A mipmapped texture
 * (flag bit 31) with a nonzero divisor gets one mip level replaced (render_texture_replace_mip_level);
 * otherwise the whole image is replaced (render_texture_copy_whole_image). A failure sets error 8, records
 * the index and returns -1; otherwise 1.
 */

s32 render_texture_upload_texels(s32 index, void *source, u32 divisor) {
    TextureName *entries;
    TextureRecord *container;
    TextureSlot *state;
    s32 result;

    render_texture_clear_error();
    entries = HOST(((TextureList *)skies_texture_list)->names_00);
    container = HOST(entries[index].record_08);
    state = HOST(container->slot_0C);
    if ((state->image_04.flags_18 & 0x80000000U) != 0 && divisor != 0) {
        result = render_texture_replace_mip_level(&state->image_04, source, divisor);
        if (result != 0) {
            texture_cache_error.error_08 = 8;
            result = -1;
            goto done;
        }
    } else {
        result = render_texture_copy_whole_image(&state->image_04, source);
        if (result != 0) {
            texture_cache_error.error_08 = 8;
            result = -1;
            goto done;
        }
    }

    result = 1;
done:
    if (result < 0) {
        texture_cache_error.index_00 = index;
    }
    return result;
}

/* --- 0x80297CC0: upload data into part of a texture of the current list --- */

/*
 * Override for src/matching/fn_80297CC0.c (upload data into part of a texture of the
 * current list): the current list is the host pointer render_texture_select_list keeps beside the
 * render state (texture_data.h), since callers build lists on the stack; the list,
 * its 12-byte name records and the cache's 0x18-byte records keep their retail
 * layout, so their pointer words hold guest addresses (guest.h). The destination
 * offset is a u32, which retail passes in a pointer parameter.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Resolves entry `index` of the current list to its cache slot and copies `size`
 * bytes from `source` to the slot's image plus `offset` (render_texture_copy_image_at_offset). A result of 7
 * sets error 8, of 4 error 4; any failure records the index and returns -1;
 * otherwise 1.
 */

s32 render_texture_upload_part(s32 index, void *source, u32 offset, u32 size) {
    TextureName *entries;
    TextureRecord *container;
    TextureSlot *state;
    s32 result;

    render_texture_clear_error();
    entries = HOST(((TextureList *)skies_texture_list)->names_00);
    container = HOST(entries[index].record_08);
    state = HOST(container->slot_0C);
    result = render_texture_copy_image_at_offset(&state->image_04, source, offset, size);
    if (result == 0) {
        goto return_one;
    }
    if (result == 7) {
        goto set_error_8;
    }
    if (result >= 7) {
        goto return_minus_one;
    }
    if (result == 4) {
        goto set_error_4;
    }
    goto return_minus_one;

set_error_8:
    texture_cache_error.error_08 = 8;
    goto return_minus_one;

set_error_4:
    texture_cache_error.error_08 = 4;

return_minus_one:
    result = -1;
    goto done;

return_one:
    result = 1;

done:
    if (result < 0) {
        texture_cache_error.index_00 = index;
    }
    return result;
}

/* --- 0x80297DA4: fill a texture name record --- */

/*
 * Override for src/matching/fn_80297DA4.c (fill a texture name record): the record is
 * the retail 12-byte texture name (texture lists index it with a 0xC stride and the
 * texture archive embeds it at entry +0x20), so its first word holds the descriptor
 * as a guest address (guest.h), which arrives as a pointer instead of an s32.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Stores the descriptor at +0x0, the flags at +0x4 and the id at +0x8.
 */

void render_texture_fill_name(TextureName *name_record, void *name, s32 texture_record, s32 flags) {
    name_record->name_00 = GUEST(name);
    name_record->flags_04 = flags;
    name_record->record_08 = texture_record;
}

/* --- 0x80297DB4: fill a texture descriptor --- */

/*
 * Override for src/matching/fn_80297DB4.c (fill a texture descriptor): the descriptor
 * keeps its retail layout (callers place it in retail-layout records, and the cache's
 * type-1 and type-2 handlers read it there), so its texel word holds a guest address
 * (guest.h), and the texel address arrives as a pointer instead of an s32.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Stores the texels at +0x0, the format word at +0x4 and the width and height at
 * +0x10 and +0x14.
 */

void render_texture_fill_descriptor(TextureDescriptor *descriptor, void *image, s32 format, s32 width, s32 height) {
    descriptor->image = GUEST(image);
    descriptor->width = width;
    descriptor->height = height;
    descriptor->format = format;
}

/* --- 0x80297DC8: bind the texture cached under a key --- */

/*
 * Override for src/matching/fn_80297DC8.c (bind the texture cached under a key): the
 * cache's 0x18-byte records keep their retail layout (the table is allocated and
 * indexed at 0x18 bytes), so a record's slot word holds a guest address (guest.h);
 * the key arrives as a u32 (a texture id) instead of a void *. The render state
 * render_state_current keeps its retail layout (config/data_layouts.json).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Returns -1 when no record holds the key. Otherwise, unless the slot's key is the
 * bound one (render state +0x48), it becomes the bound key, the record's palette mode
 * goes to +0x4C and the slot's texture is loaded into texture map 0 (render_texture_init_gx_object).
 * Returns 1.
 */

/*
 * render_texture_bind_by_key: binds the texture cached under a key.
 *
 * Game: binds a texture by its id, for example 0x1869E, the menu atlas the screen capture
 *   writes into.
 * In: the texture key (u32); the cache's 0x18-byte records; the render state render_state_current.
 * Out: -1 when no record holds the key, else 1.
 * Side effects: unless the key is already bound (+0x48), stores it there and the record's
 *   palette mode at +0x4C, and loads the slot's texture into texture map 0 (render_texture_init_gx_object).
 * Confirmed: read from code; a temporary print of the bound texture's header here gave the
 *   key, size and format of the world-map panel's atlas to find in Dolphin's texture dump
 *   (the development notes, "A frame copied into part of a texture").
 */
s32 render_texture_bind_by_key(u32 texture_key) {
    s32 index = render_texture_find_record_by_key(texture_key);
    TextureRecord *entry;
    TextureSlot *value;
    u32 current;

    if (index < 0) {
        return -1;
    }

    entry = &texture_record_table[index];
    value = HOST(entry->slot_0C);
    current = value->key_00;

    if (render_state_current.current_48 != current) {
        render_state_current.current_48 = current;
        render_state_current.palette_4C = entry->palette_08;
        render_texture_init_gx_object(&value->image_04, 0);
    }

    return 1;
}

/* --- 0x80297E3C: pack a texture cache record's hardware words --- */

/*
 * Override for src/matching/fn_80297E3C.c (pack a texture cache record's hardware
 * words): the cache's 0x18-byte records keep their retail layout (the table is
 * allocated and indexed at 0x18 bytes), so a record's slot word holds a guest address
 * (guest.h); the slot's image word at +0x20 is also a guest address, which the
 * control word packs (>> 3) as retail packs the console address.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Packs the width and height size codes (8 .. 0x400 -> 0 .. 7) into the record's
 * first word, and into its control word the slot's flag bits (mipmap, palette,
 * filter), the image address >> 3 and, for palette formats, the record's palette
 * mode.
 */

#define SET_REG_FIELD(reg, size, shift, value) \
    do { \
        (reg) = ((u32)(reg) & ~(((1 << (size)) - 1) << (shift))) | \
                ((u32)(value) << (shift)); \
    } while (0)

#define SET_MASKED_FIELD(reg, mask, value) \
    do { \
        (reg) = ((u32)(value) & (mask)) | ((u32)(reg) & ~(mask)); \
    } while (0)

static inline u32 size_code(u32 size) {
    u32 code;

    if (size == 8) {
        code = 0;
    } else if (size == 0x10) {
        code = 1;
    } else if (size == 0x20) {
        code = 2;
    } else if (size == 0x40) {
        code = 3;
    } else if (size == 0x80) {
        code = 4;
    } else if (size == 0x100) {
        code = 5;
    } else if (size == 0x200) {
        code = 6;
    } else if (size == 0x400) {
        code = 7;
    }
    return code;
}

void render_texture_pack_hardware_words(TextureRecord *entry) {
    u32 code;
    u32 width_code;
    u32 height_code;
    u32 bits;
    u32 inverted;
    u32 control;
    int kind;
    TextureSlot *object;

    object = HOST(entry->slot_0C);

    code = 0;
    width_code = size_code(object->image_04.width_0C);
    SET_REG_FIELD(code, 3, 3, width_code);
    height_code = size_code(object->image_04.height_10);
    SET_REG_FIELD(code, 3, 0, height_code);
    entry->size_code_00 = code;

    kind = (object->image_04.format_00 >> 16) & 0xFF00;
    control = object->image_04.palette_format_08;
    bits = ((object->image_04.flags_18 & 1) << 31) | ((object->image_04.flags_18 & 8) << 27);
    inverted = ~(object->image_04.flags_18 & 4);
    SET_MASKED_FIELD(control, 0xC0000000, bits);
    SET_MASKED_FIELD(control, 0x04000000, inverted << 24);
    SET_MASKED_FIELD(control, 0x02000000, (object->image_04.flags_18 & 0x10) << 21);
    control = (control & 0xFF800000) | (object->image_04.data_1C >> 3);

    switch (kind) {
    case 0x500:
    case 0x600:
    case 0x1300:
    case 0x1400:
        SET_MASKED_FIELD(control, 0x07E00000, (entry->palette_08 & 0x3F) << 21);
        break;
    case 0x700:
    case 0x800:
    case 0x1500:
    case 0x1600:
        SET_MASKED_FIELD(control, 0x07E00000, (entry->palette_08 & 0x30) << 21);
        break;
    }
    entry->control_04 = control;
}

/* --- 0x8029800C: whether a format is palettised (8, 9, 10) --- */

int render_texture_format_is_palettised(int value_wide) { unsigned char value = (unsigned char)value_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (value) {
    case 8:
    case 9:
    case 10:
        return 1;
    default:
        return 0;
    }
}

/* --- 0x80298034: a texture's file name with its extension --- */

/*
 * Game: the file name a texture is loaded from. A texture list names its textures
 *   without saying which kind of file they are; the loader (texture_list_load_gvr) tries each
 *   name with one extension and then another.
 * In: resource, the name; suffix, the extension to give it (with its dot).
 * Out: dst, the name with the extension. A name that already ends in a dot and three
 *   characters keeps them if they are the suffix (compared in upper case); any other
 *   name, with an extension or without, has the suffix appended. Returns dst.
 * Side effects: none beyond dst.
 * Confirmed: read from the code (2026-11-15); not traced in a run.
 */
char *render_texture_file_name(char *dst, const char *resource, const char *suffix)
{
    s8 *cursor;
    s8 value;
    s8 extension[5];
    int length;
    int upper;

    length = strlen(resource);
    if (length > 4) {
        /* Retail adds the length to the address as a 32-bit integer; a host address need
         * not fit one (porting rules, "Pointer width and alignment"), so the port keeps it
         * a pointer. */
        fn_8025F120(extension, resource + length - 4);
        cursor = (s8 *)extension;
        while ((value = *cursor) != '\0') {
            upper = value;
            *cursor = (upper == -1) ? -1 : upper_case_table[(u8)upper];
            cursor++;
        }
    } else {
        extension[0] = '\0';
    }

    if (extension[0] == '.') {
        if (fn_8025EF88((const u8 *)extension, (const u8 *)suffix) != 0) {
            fn_8025F120(dst, resource);
            return fn_8025F0B0(dst, suffix);
        }

        return fn_8025F120(dst, resource);
    }

    fn_8025F120(dst, resource);
    return fn_8025F0B0(dst, suffix);
}

/* --- 0x80298144: clear a released texture cache record and its slot --- */

/*
 * Override for src/matching/fn_80298144.c (clear a released texture cache record and
 * its slot): the cache's 0x18-byte records keep their retail layout (the table is
 * allocated and indexed at 0x18 bytes), so a record's slot word holds a guest address
 * (guest.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * A slot with no references left is emptied (key -1, the texture's header words
 * zeroed) and the live count render_texture_live_count dropped; a record with no references left
 * is emptied (mode -1, no slot).
 */

void render_texture_clear_released_record(TextureRecord *state) {
    TextureSlot *child = HOST(state->slot_0C);

    if ((s32)child->references_44 <= 0) {
        child->key_00 = -1;
        child->image_04.format_00 = 0;
        child->image_04.field_04 = 0;
        child->image_04.palette_format_08 = 0;
        child->image_04.width_0C = 0;
        child->image_04.height_10 = 0;
        child->image_04.size_14 = 0;
        child->image_04.flags_18 = 0;
        child->image_04.data_1C = 0;
        render_texture_live_count--;
    }

    if ((s32)state->references_10 <= 0) {
        state->palette_08 = -1;
        state->size_code_00 = 0;
        state->control_04 = 0;
        state->slot_0C = 0;
        state->field_14 = 0;
    }
}

/* --- 0x802981B8: find the texture cache record for a key and mode --- */

/*
 * Override for src/matching/fn_802981B8.c (find the texture cache record for a key
 * and mode): the cache's 0x18-byte records keep their retail layout (the table is
 * allocated and indexed at 0x18 bytes), so a record's slot word holds a guest
 * address (guest.h); the key is the slot's u32 first word and arrives as a u32
 * instead of a void *.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Returns the index of the first record whose mode is `key` and whose slot holds
 * `owner`, or -1.
 */

int render_texture_find_record_by_key_and_mode(u32 owner, u32 key)
{
    int i;
    TextureRecord *record;

    record = texture_record_table;
    for (i = 0; i < texture_record_count; record++, i++) {
        if (record->palette_08 == key && record->slot_0C != 0 &&
            ((TextureSlot *)HOST(record->slot_0C))->key_00 == owner) {
            return i;
        }
    }
    return -1;
}

/* --- 0x80298210: take a free texture cache record and slot --- */

/*
 * Override for src/matching/fn_80298210.c (take a free texture cache record and
 * slot): the cache's 0x18-byte records keep their retail layout (the table is
 * allocated and indexed at 0x18 bytes), so a record's slot word is a 4-byte guest
 * address (guest.h) that is only tested against zero here.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Returns the index of the first record without a slot (*out_record), and, when
 * asked, the first slot whose key is 0xFFFFFFFF (*out_slot). With none free it sets
 * error 7 in texture_cache_error and returns -1.
 */

int render_texture_take_free_record(TextureRecord **out_record, TextureSlot **out_slot) {
    s32 i;
    TextureRecord *record;
    s32 result;

    *out_record = 0;
    record = texture_record_table;
    for (i = 0; i < texture_record_count; record++, i++) {
        if (record->slot_0C == 0) {
            *out_record = record;
            result = i;
            break;
        }
    }

    if (*out_record == 0) {
        texture_cache_error.error_08 = 7;
        return -1;
    }

    if (out_slot != 0) {
        s32 j;
        TextureSlot *slot;

        *out_slot = 0;
        slot = texture_slot_table;
        for (j = 0; j < texture_slot_count; slot++, j++) {
            if (slot->key_00 == 0xFFFFFFFFU) {
                *out_slot = slot;
                break;
            }
        }
        if (*out_slot == 0) {
            texture_cache_error.error_08 = 7;
            return -1;
        }
        return result;
    }
    return result;
}

/* --- 0x802982F0: find the texture cache record for a key --- */

/*
 * Override for src/matching/fn_802982F0.c (find the texture cache record for a key):
 * the cache's 0x18-byte records keep their retail layout (the table is allocated and
 * indexed at 0x18 bytes), so a record's slot word holds a guest address (guest.h);
 * the key is the slot's u32 first word and arrives as a u32 instead of a void *
 * (callers pass a texture id or an image's global index).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Returns the index of the first record with a slot holding `owner`, or -1.
 */

int render_texture_find_record_by_key(u32 owner) {
    int i;
    for (i = 0; i < texture_record_count; i++) {
        if (texture_record_table[i].slot_0C != 0 &&
            owner == ((TextureSlot *)HOST(texture_record_table[i].slot_0C))->key_00) {
            return i;
        }
    }
    return -1;
}

/* --- 0x8029833C: install and reset the texture cache's slot table --- */

/* Install the slot table and reset every slot to an empty handle. */

void render_texture_install_slot_table(TextureSlot *slots, s32 count)
{
    s32 i;

    texture_slot_table = slots;
    texture_slot_count = count;
    for (i = 0; i < count; i++) {
        slots->key_00 = 0xFFFFFFFF;
        slots->image_04.format_00 = 0;
        slots->image_04.field_04 = 0;
        slots->image_04.palette_format_08 = 0;
        slots->image_04.width_0C = 0;
        slots->image_04.height_10 = 0;
        slots->image_04.size_14 = 0;
        slots->image_04.flags_18 = 0;
        slots->image_04.data_1C = 0;
        slots->references_44 = 0;
        slots++;
    }
}

/* --- 0x80298544: install and reset the texture cache's record table --- */

/*
 * Override for src/matching/fn_80298544.c (install and reset the texture cache's
 * record table): the records keep their retail 0x18 bytes (boot allocates 0x400 of
 * them in 0x6000 bytes, and capture_find_or_setup_texture, capture_reload_texture and capture_release_texture step through
 * them at 0x18), so the slot word at +0xC is a 4-byte guest address (guest.h); a host
 * pointer would make the records 0x20 bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Install the record table and reset every record (key -1, no object).
 */

void render_texture_install_record_table(TextureRecord *records, s32 count)
{
    s32 i;

    texture_record_table = records;
    texture_record_count = count;
    for (i = 0; i < count; i++) {
        records->size_code_00 = 0;
        records->control_04 = 0;
        records->palette_08 = -1;
        records->slot_0C = 0;
        records->references_10 = 0;
        records->field_14 = 0;
        records++;
    }
}

/* --- 0x80298694: copy data over a texture's whole image --- */

/*
 * Override for src/matching/fn_80298694.c (copy data over a texture's whole image):
 * the texture in the cache slot keeps its retail layout (slots are allocated and
 * indexed at 0x48 bytes), so its image word at +0x1C holds a guest address (guest.h)
 * and its buffer size at +0x14 is a u32, both of which retail reads as pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Copies the texture's buffer size of bytes from `source` to its image and flushes them
 * (render_texture_copy_and_flush). Returns 0.
 */

int render_texture_copy_whole_image(TextureImage *image, void *source) {
    render_texture_copy_and_flush(HOST(image->data_1C), source, image->size_14, 0);
    return 0;
}

/* --- 0x802986C8: copy data into a texture's image at an offset --- */

/*
 * Override for src/matching/fn_802986C8.c (copy data into a texture's image at an
 * offset): the texture in the cache slot keeps its retail layout (slots are allocated
 * and indexed at 0x48 bytes), so its image word at +0x1C holds a guest address
 * (guest.h); retail adds that word, read as an int, to the offset it takes in a
 * pointer parameter. The offset is a u32 here.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Copies `size` bytes from `source` to the image plus `offset` and flushes them
 * (render_texture_copy_and_flush). Returns 0.
 */

int render_texture_copy_image_at_offset(TextureImage *image, void *source, u32 offset, u32 size) {
    u8 *destination = (u8 *)HOST(image->data_1C) + offset;
    render_texture_copy_and_flush(destination, source, size, 0);
    return 0;
}

/* --- 0x80298700: free the image of a record's slot --- */

int render_texture_free_slot_image(TextureRecord *texture_record) {
    int ret;
    int result;

    result = render_texture_free_image(&((TextureSlot *)skies_host_address(texture_record->slot_0C))->image_04);
    ret = 1;
    if (result != 0) {
        ret = -1;
    }

    return ret;
}

/* --- 0x8029873C: build the texture of a new cache record --- */

/*
 * Override for src/matching/fn_8029873C.c (build the texture of a new cache record):
 * the cache's 0x18-byte records keep their retail layout (the table is allocated and
 * indexed at 0x18 bytes), so a record's slot word holds a guest address (guest.h);
 * the texture header's first word is the u32 format word (render_texture_walk_to_header's Header),
 * which retail declares as a pointer, moving the size past it on a 64-bit host.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Sets up the slot's texture with the header's width, height and format word and
 * allocates its image (render_texture_setup_and_allocate). A failure sets error 6 and returns -1; else 1.
 */

int render_texture_build_new_record(TextureRecord *texture_record, TextureHeader *header) {
    if (render_texture_setup_and_allocate(&((TextureSlot *)HOST(texture_record->slot_0C))->image_04, header->width_04, header->height_06, header->format_00) != 0) {
        texture_cache_error.error_08 = 6;
        return -1;
    }

    return 1;
}

/* --- 0x80298798: walk a Ninja PVR/GVR texture image's chunks to its texture header --- */

/*
 * Override for src/matching/fn_80298798.c (walk a Ninja PVR/GVR texture image's
 * chunks to its texture header): each chunk tag is loaded big-endian, as the
 * console's native load reads it, before retail's byte reversal. The image's tags
 * stay as their disc bytes while its numeric fields are already in host order
 * (texture_data.h, converted at registration by texture_cache_register_gvr), so the length, index
 * and header reads below give the console's values unchanged.
 * Port rule: preserve retail ABI and data assumptions;
 * plan section 5.3.
 *
 * `*id` is preset to 0xFFFFFFFF. "PVRT" copies the 8-byte header (format, width,
 * height) and byte-reverses its fields; "GVRT" copies it as it is; either ends the
 * walk and returns the stream just past the chunk's 16-byte prefix. "GBIX" stores the
 * byte-reversed global index, "GCIX" the index as it is, and both skip their payload.
 * A tag that reads as reversed "GBIX" marks a word-swapped file: retail reverses the
 * whole GBIX + PVRT prefix in place and parses it again (the host keeps that as it
 * is; no GameCube file takes it). Any other tag sets error 4 and returns null.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

static inline void reverse_word_in_place(u32 *word)
{
    u32 value = *word;
    *word = (value >> 24) | ((value >> 8) & 0xFF00)
        | ((value << 8) & 0xFF0000) | (value << 24);
}
static inline u16 reverse_half(int value_wide)
{
    u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    return ((value & 0x00FFu) << 8) | ((value & 0xFF00u) >> 8);
}
u32 *render_texture_walk_to_header(TextureHeader *header, u32 *id, u32 *stream)
{
    u32 tag;
    if (id) *id = 0xFFFFFFFF;
    do {
        /* The console's native load of the tag bytes. */
        tag = skies_texture_load_be32(stream);
        reverse_word_in_place(&tag);
        switch (tag) {
        case 0x54525650:
            block_copy_bytes(header,stream+2,8);
            stream += 4;
            reverse_word_in_place(&header->format_00);
            header->width_04 = reverse_half(header->width_04);
            header->height_06 = reverse_half(header->height_06);
            break;
        case 0x54525647:
            block_copy_bytes(header,stream+2,8);
            stream += 4;
            break;
        case 0x58494247: {
            u32 length = stream[1];
            reverse_word_in_place(&length);
            stream += 2;
            if (id) {
                u32 index = *stream;
                reverse_word_in_place(&index);
                *id = index;
            }
            stream += length / 4;
            break;
        }
        case 0x58494347: {
            u32 length = stream[1];
            reverse_word_in_place(&length);
            stream += 2;
            if (id) *id = *stream;
            stream += length / 4;
            break;
        }
        case 0x47424958: {
            u32 *start;
            u32 count;
            u32 i;
            /* Read the length at word five and return to the chunk start.
               The rewind accounts for retail's zero net cursor step at 802988F0. */
            stream += 5;
            count = (*stream++ + 24) / 4;
            start = (stream -= 6);
            for (i = 0; i < count; stream++,i++) {
                reverse_word_in_place(stream);
            }
            stream = start;
            break;
        }
        default:
            texture_cache_error.error_08 = 4;
            return 0;
        }
    } while (tag != 0x54525650 && tag != 0x54525647);
    return stream;
}

/* --- 0x80298A04: bind a texture cache record to a texture list entry --- */

/*
 * Override for src/matching/fn_80298A04.c (bind a texture cache record to a texture
 * list entry): the cache's 0x18-byte records and 0x48-byte slots, the 8-byte list and
 * its 12-byte name records keep their retail layout (the tables are allocated and
 * indexed at retail sizes; lists live in model files and retail-layout records), so
 * the list's entry word, the records' slot words and the names' record words hold
 * guest addresses (guest.h). The cache key `owner` is a u32 (0xFFFFFFFF for none)
 * and is the slot's first word. The callees render_texture_acquire_record and render_texture_format_is_palettised take the
 * format's low byte, which retail passed unnarrowed to unprototyped declarations.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Asks render_texture_acquire_record for an existing record for (owner, mode, format). On "none" it
 * takes a free record and slot (render_texture_take_free_record), builds the texture in the slot
 * (render_texture_build_new_record), stores the owner in the slot unless it is 0xFFFFFFFF, keeps `mode`
 * as the record's palette mode for formats 8-10 (render_texture_format_is_palettised) and -1 otherwise,
 * finalises the record (render_texture_pack_hardware_words), sets both reference counts to 1 and bumps the
 * live count render_texture_live_count. The record is bound to the entry (resource word = record,
 * flag 0x200000). Returns 1 for an existing record, 0 for a new one, -1 on failure
 * (*out_index -1 after a failed build).
 */

/* Same body as render_texture_bind_record_to_entry_wrapper (same unit); retail inlines it at both call sites. */
static inline void bind_record(TextureList *object, int binding_index, int record_index)
{
    TextureName *bindings = HOST(object->names_00);

    bindings[binding_index].record_08 = GUEST(&texture_record_table[record_index]);
    bindings[binding_index].flags_04 |= 0x200000;
}

/* Binds cache record *out_index to object->names_00[binding_index]. Returns 1
 * when render_texture_acquire_record found an existing record, 0 after creating a new one, and
 * -1 when the lookup or the creation fails. */
s32 render_texture_bind_record_to_entry(TextureList *object, u32 binding_index, u32 owner,
                u32 mode, TextureHeader *texture, s32 *out_index)
{
    TextureSlot *slot;
    TextureRecord *record;
    s32 result;
    s32 status;
    s32 palette;

    switch (render_texture_acquire_record(owner, mode, (u8)texture->format_00, out_index)) {
    case -1:
        return -1;
    case 0:
        result = render_texture_take_free_record(&record, &slot);
        if (result < 0) {
            result = -1;
        } else {
            record->slot_0C = GUEST(slot);
            status = render_texture_build_new_record(record, texture);
            if (status != 1) {
                record->slot_0C = 0;
                result = -1;
            } else {
                if (owner != 0xFFFFFFFF) {
                    ((TextureSlot *)HOST(record->slot_0C))->key_00 = owner;
                }
                palette = render_texture_format_is_palettised((u8)texture->format_00);
                if (palette) {
                    record->palette_08 = mode;
                } else {
                    record->palette_08 = -1;
                }
                render_texture_pack_hardware_words(record);
                record->references_10 = 1;
                ((TextureSlot *)HOST(record->slot_0C))->references_44 = 1;
                render_texture_live_count++;
            }
        }
        *out_index = result;
        if (*out_index < 0) {
            return -1;
        }
        bind_record(object, binding_index, *out_index);
        return 0;
    case 1:
        bind_record(object, binding_index, *out_index);
        return 1;
    default:
        return -1;
    }
}

/* --- 0x80298BCC: release a cache record by index --- */

void render_texture_release_record_by_index(s32 index) {
    render_texture_release_record(&texture_record_table[index]);
}

/* --- 0x80298BF8: copy an image's texels into its texture cache slot --- */

/*
 * Override for src/matching/fn_80298BF8.c (copy an image's texels into its texture
 * cache slot): the cache's 0x18-byte records keep their retail layout (the table is
 * allocated and indexed at 0x18 bytes), so a record's slot word holds a guest address
 * (guest.h); the copy's destination offset is passed as a u32 instead of a pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * With no slot it sets error 1 and returns -1. Otherwise it copies the texture's
 * buffer size (slot +0x18) of texels from `input` to the start of the slot's image
 * (render_texture_copy_image_at_offset); a failure sets error 8 and returns -1. Returns 1.
 */

s32 render_texture_copy_texels_to_slot(s32 record_index, void *input) {
    TextureSlot *resource = HOST(texture_record_table[record_index].slot_0C);

    if (resource == 0) {
        texture_cache_error.error_08 = 1;
        return -1;
    }

    if (render_texture_copy_image_at_offset(&resource->image_04, input, 0, resource->image_04.size_14) != 0) {
        texture_cache_error.error_08 = 8;
        return -1;
    }
    return 1;
}

/* --- 0x80298C78: bind a texture cache record to a texture list entry --- */

/*
 * Override for src/matching/fn_80298C78.c (bind a texture cache record to a texture
 * list entry): the 8-byte list and its 12-byte name records keep their retail layout
 * (lists live in model files and retail-layout records and are indexed at 0xC), so
 * the list's entry word and the name's record word hold guest addresses (guest.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Points entry `record_index` at cache record `resource_index` and sets its bound
 * flag 0x200000.
 */

void render_texture_bind_record_to_entry_wrapper(TextureList *object, int record_index, int resource_index) {
    TextureName *records = HOST(object->names_00);

    records[record_index].record_08 = GUEST(&texture_record_table[resource_index]);
    records[record_index].flags_04 |= 0x200000;
}

/* --- 0x80298CAC: acquire the texture cache record for a key --- */

/*
 * Override for src/matching/fn_80298CAC.c (acquire the texture cache record for a
 * key): the cache's 0x18-byte records keep their retail layout (the table is
 * allocated and indexed at 0x18 bytes), so a record's slot word holds a guest
 * address (guest.h); the key `owner` is the slot's u32 first word and travels as a
 * u32 instead of a void *.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Kinds 8-10 use a per-mode record: with no base record for the key it returns 0
 * (*out_index -1); otherwise it takes the key's record for this mode (render_texture_find_record_by_key_and_mode),
 * bumping its and its slot's references, or creates one (render_texture_take_free_record) on the base
 * record's slot with this mode, finalised by render_texture_pack_hardware_words, and returns 1 (-1 when no
 * record is free). Other kinds use the base record itself: 0 when there is none,
 * else its references are bumped and 1 returned.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Acquires a cache entry for owner. Kinds 8-10 use a per-mode entry, created
 * from the owner's base entry when none exists yet. Returns 1 with the entry
 * index in *out_index, 0 when the owner has no base entry, or -1 when no free
 * entry is left. */
s32 render_texture_acquire_record(u32 owner, u32 mode, int kind_wide, s32 *out_index)
{
    u8 kind = (u8)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    TextureRecord *entry;
    s32 base = render_texture_find_record_by_key(owner);
    s32 index;

    if (render_texture_format_is_palettised(kind)) {
        if (base < 0) {
            *out_index = -1;
            return 0;
        }
        index = render_texture_find_record_by_key_and_mode(owner, mode);
        if (index < 0) {
            index = render_texture_take_free_record(&entry, 0);
            if (index < 0) {
                return -1;
            }
            entry->palette_08 = mode;
            entry->slot_0C = texture_record_table[base].slot_0C;
            ((TextureSlot *)HOST(entry->slot_0C))->references_44++;
            entry->references_10 = 1;
            entry->field_14 = texture_record_table[base].field_14;
            render_texture_pack_hardware_words(entry);
            *out_index = index;
            return 1;
        }
        *out_index = index;
        texture_record_table[index].references_10++;
        ((TextureSlot *)HOST(texture_record_table[index].slot_0C))->references_44++;
        return 1;
    }
    *out_index = base;
    if (base < 0) {
        return 0;
    }
    texture_record_table[base].references_10++;
    ((TextureSlot *)HOST(texture_record_table[base].slot_0C))->references_44++;
    return 1;
}

/* --- 0x80298E48: clear the texture error --- */

void render_texture_clear_error(void) {
    texture_cache_error.index_00 = -1;
    texture_cache_error.key_04 = -1;
    texture_cache_error.error_08 = 0;
    texture_cache_error.field_0C = 0;
    texture_cache_error.field_10 = 0;
}

/* --- 0x80298E6C: the texture error --- */

u8 *render_texture_get_error(void) {
    return (u8 *)&texture_cache_error;
}

/* --- 0x80298E78: texture memory figures --- */

u32 render_texture_memory_figures(u32 figure) {
    u32 value0;
    u32 value1;

    if (figure == 2) {
        return texture_memory_at_setup;
    }

    render_texture_memory_in_use(&value0, &value1);
    if (figure == 0) {
        return value0;
    }
    return value1;
}

/* --- 0x80298ED0: invalidate the texture caches for an entry of the current list --- */

/*
 * Override for src/matching/fn_80298ED0.c (invalidate the texture caches for an
 * entry of the current list): the current list is the host pointer render_texture_select_list
 * keeps beside the render state (texture_data.h); the list, its 12-byte name records
 * and the cache's 0x18-byte records keep their retail layout, so their pointer words
 * hold guest addresses (guest.h). The render state render_state_current keeps its retail
 * layout (config/data_layouts.json). The search of texture_cache_regions compares each
 * region's +0x20 word, which retail declares as a pointer, with the slot's GX object
 * address (+0x24) as a guest address; its result is unused, as in retail.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Returns -1 for an index past the list's count. Otherwise invalidates all eight
 * texture cache regions (fn_80250744), clears the bound key and palette (+0x48,
 * +0x4C) and returns 0.
 */

/*
 * render_texture_invalidate_entry: invalidates the texture caches for an entry of the current texture list.
 *
 * Game: makes the next draw of a texture of the current list upload it again (inferred
 *   from the cache invalidation).
 * In: index, the entry of the list render_texture_select_list selected.
 * Out: -1 for an index past the list's count, else 0.
 * Side effects: invalidates all eight texture cache regions (fn_80250744), clears the
 *   render state's bound key and palette (render_state_current +0x48, +0x4C).
 * Confirmed: read from code; one of the three texture-list callees whose list must be
 *   retail layout (the development notes "A Ninja texture list keeps retail layout
 *   wherever it goes").
 */
s32 render_texture_invalidate_entry(u32 index)
{
    TextureList *list;
    TextureName *entries;
    u32 target;
    s32 k;

    list = skies_texture_list;
    if (list->count_04 <= index) {
        return -1;
    }
    entries = HOST(list->names_00);
    target = ((TextureRecord *)HOST(entries[index].record_08))->slot_0C + 0x24;
    for (k = 0; k < 8; k++) {
        if (texture_cache_regions[k].target_20 == target) {
            break;
        }
    }
    for (k = 0; k < 8; k++) {
        fn_80250744(&texture_cache_regions[k]);
    }
    render_state_current.current_48 = -1;
    render_state_current.palette_4C = -1;
    return 0;
}

/* --- 0x80298FE4: bind a texture of the current list --- */

/*
 * Override for src/matching/fn_80298FE4.c (bind a texture of the current list): the
 * current list is the host pointer render_texture_select_list keeps beside the render state
 * (texture_data.h), since callers build lists on the stack; the list, its 12-byte
 * name records and the cache's 0x18-byte records keep their retail layout, so their
 * pointer words hold guest addresses (guest.h). The render state render_state_current keeps
 * its retail layout (config/data_layouts.json).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Select resource entry index: publish its slot's key (+0x48) and its record's palette
 * mode (+0x4C) in the render state, then load the slot's texture into texture map 0
 * (render_texture_init_gx_object). Returns 1.
 */

/* Select resource entry index: publish its descriptor header and count, then load its data. */
s32 render_texture_bind_current_list(s32 index)
{
    TextureName *entries;
    TextureRecord *sub;
    TextureSlot *desc;

    entries = HOST(((TextureList *)skies_texture_list)->names_00);
    sub = HOST(entries[index].record_08);
    desc = HOST(sub->slot_0C);
    render_state_current.current_48 = desc->key_00;
    render_state_current.palette_4C = sub->palette_08;
    render_texture_init_gx_object(&desc->image_04, 0);
    return 1;
}

/* --- 0x80299040: select the current texture list --- */

/*
 * Override for src/matching/fn_80299040.c (select the current texture list): the
 * list is kept as a host pointer beside the render state (texture_data.h) instead of
 * in its 4-byte word render_state_current + 0x44, since callers pass lists on their stack
 * (texture_slot_draw_model_with_motion, route_object_draw_animated, effect_object_draw_offset), which have no guest address. The units
 * that read the current list read that pointer; the retail word is left as it is.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Makes `resource` (an 8-byte texture list: entries, count) the list later texture
 * selections index (render_texture_bind_current_list, material_bind_list_texture and the upload helpers). Returns 1.
 */

/*
 * render_texture_select_list: selects the current texture list.
 *
 * Game: chooses the model's texture list that later texture selections index
 *   (render_texture_bind_current_list, material_bind_list_texture, the upload helpers) before a model or sprite is drawn.
 * In: resource, an 8-byte texture list {entries, count} at retail layout; callers may pass
 *   one on their stack (texture_slot_draw_model_with_motion, route_object_draw_animated, effect_object_draw_offset).
 * Out: 1.
 * Side effects: sets skies_texture_list (the host stand-in for render_state_current + 0x44).
 * Confirmed: read from code; the "Eff_ScreenFX1" render record stored its list as {host
 *   pointer, count} and the cache read the pointer's high word as the count; callers of
 *   this function are where to check (the development notes "A Ninja texture list keeps
 *   retail layout wherever it goes").
 */
s32 render_texture_select_list(void *resource) {
    skies_texture_list = resource;
    return 1;
}

/* --- 0x80299058: reset the texture cache --- */

void render_texture_reset_cache(void) {
    render_texture_release_all_slots();
}

/* --- 0x80299078: install the cache's record and slot tables --- */

void render_texture_install_tables(TextureRecord *records, s32 record_count, TextureSlot *slots, s32 slot_count) {
    render_texture_install_record_table(records, record_count);
    render_texture_install_slot_table(slots, slot_count);
}

/* --- 0x802990BC: copy a square 16-bit image into twiddled order --- */

static inline u32 render_texture_twiddle_16bit_spread(u32 value)
{
    return (value & 1) | ((value & 2) << 1) | ((value & 4) << 2) | ((value & 8) << 3) |
           ((value & 0x10) << 4) | ((value & 0x20) << 5) | ((value & 0x40) << 6) |
           ((value & 0x80) << 7) | ((value & 0x100) << 8);
}

void render_texture_twiddle_16bit(u16 *destination, s16 *source, s32 size)
{
    s32 y;
    s32 x;
    s16 *line;
    u32 spreadY;

    for (y = 0; y < size; y++) {
        spreadY = render_texture_twiddle_16bit_spread(y) | ((y & 0x200) << 9);
        line = &source[y * size];
        for (x = 0; x < size; x++) {
            destination[spreadY | ((render_texture_twiddle_16bit_spread(x) | ((x & 0x200) << 9)) << 1)] = line[x];
        }
    }
    DCFlushRange(destination, size);
}

/* --- 0x802994B0: report an image allocation failure (does nothing) --- */

int render_texture_report_allocation_failure(void) {
    return 0;
}

/* --- 0x802994B8: copy into a texture image and flush it --- */

/*
 * Override for src/matching/fn_802994B8.c (copy into a texture image and flush it):
 * the length is a u32, which retail declares as a pointer and passes on to the copy
 * and the cache flush.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Copies `size` bytes from `source` to `destination` (block_copy_bytes), flushes them from the data
 * cache and returns 0.
 */

int render_texture_copy_and_flush(void *destination, void *source, u32 size, int unused3) {
    block_copy_bytes(destination, source, size);
    DCFlushRange(destination, size);
    return 0;
}

/* --- 0x80299500: allocate a texture's image --- */

/*
 * Override for src/matching/fn_80299500.c (allocate a texture's image): the texture
 * heap's index texture_heap is laid out as the void * render_setup_for_screen_size stores it in
 * (config/retail_data.json; game_boot widens the index into the pointer), so it is
 * read as that pointer and narrowed back to the int index, where the decomp read the
 * slot's first 4 bytes as an int.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Allocates `size` bytes from the texture heap (heap_allocate_zeroed) into *out and returns 0,
 * or 3 when the heap has no room.
 */

int render_texture_allocate_image(void *unused0, u32 size, void **out) {
    int result;

    *out = heap_allocate_zeroed((int)(__INTPTR_TYPE__)texture_heap, size);
    result = 3;
    if (*out != 0) {
        result = 0;
    }
    return result;
}

/* --- 0x8029954C: copy a texture's image out --- */

/*
 * Override for src/matching/fn_8029954C.c (copy a texture's image out): the texture
 * in the cache slot keeps its retail layout (slots are allocated and indexed at 0x48
 * bytes), so its buffer size at +0x14 is a u32 and its image word at +0x1C a guest
 * address (guest.h), both of which retail declares as pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Copies the texture's buffer size of bytes from its image to `destination`, flushes them
 * and returns 0.
 */

int render_texture_copy_out(void *destination, TextureImage *image) {
    TextureImage *obj = image;

    block_copy_bytes(destination, HOST(obj->data_1C), obj->size_14);
    DCFlushRange(destination, obj->size_14);
    return 0;
}

/* --- 0x8029959C: free a texture's image --- */

/*
 * Override for src/matching/fn_8029959C.c (free a texture's image): the texture in
 * the cache slot keeps its retail layout (slots are allocated and indexed at 0x48
 * bytes), so its image word at +0x1C holds a guest address (guest.h); the heap index
 * texture_heap is laid out as the void * render_setup_for_screen_size stores it in
 * (config/retail_data.json; game_boot widens the index into the pointer), so it is
 * read as that pointer and narrowed back to the int index.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Frees the image to the texture heap texture_heap and returns 0.
 */

int render_texture_free_image(TextureImage *image) {
    TextureImage *obj = image;

    heap_free((int)(__INTPTR_TYPE__)texture_heap, HOST(obj->data_1C));
    return 0;
}

/* --- 0x802995CC: replace one mip level of a texture's image --- */

/*
 * Override for src/matching/fn_802995CC.c (replace one mip level of a texture's
 * image): the texture in the cache slot keeps its retail layout (slots are allocated
 * and indexed at 0x48 bytes), so its format at +0x0 is a u32, which retail declares
 * as a pointer, and its image word at +0x1C holds a guest address (guest.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * The level is log2(width / divisor) (1 -> 0 .. 1024 -> 10; other quotients are used
 * as they are). Copies the bytes between that level's offset and the next one's in the
 * texture's buffer layout (fn_8024FBAC) from `source` into the image at that offset,
 * flushes them and returns 0.
 */

s32 render_texture_replace_mip_level(TextureImage *state, const void *source, s32 divisor) {
    s32 width;
    s32 height;
    u32 base_source;
    s32 level;
    s32 start;
    s32 end;
    u8 *destination;

    width = state->width_0C;
    height = state->height_10;
    level = width / divisor;
    base_source = state->format_00;
    switch (level) {
    case 1: level = 0; break;
    case 2: level = 1; break;
    case 4: level = 2; break;
    case 8: level = 3; break;
    case 16: level = 4; break;
    case 32: level = 5; break;
    case 64: level = 6; break;
    case 128: level = 7; break;
    case 256: level = 8; break;
    case 512: level = 9; break;
    case 1024: level = 10; break;
    }

    start = fn_8024FBAC((u16)width, (u16)height, base_source, 1, (u8)level);
    end = fn_8024FBAC((u16)width, (u16)height, base_source, 1,
                      (u8)(level + 1));
    width = end - start;
    destination = HOST(state->data_1C);
    block_copy_bytes(destination + start, source, (u32)width);
    DCFlushRange(destination + start, (u32)width);
    return 0;
}

/* --- 0x80299744: texture memory in use and free (reports zero) --- */

u32 render_texture_memory_in_use(u32 *bytes_out, u32 *count_out) {
    u32 zero = 0;

    *bytes_out = zero;
    *count_out = zero;
    return zero;
}

/* --- 0x80299758: a 0x10-byte record of tlut_regions --- */

void *render_texture_record_of_5bc0(int index) {
    return tlut_regions + index * 0x10;
}

/* --- 0x8029976C: initialise a texture's GX object and load it into a texture map --- */

/*
 * Override for src/matching/fn_8029976C.c (initialise a texture's GX object and load
 * it into a texture map): the texture keeps its retail 0x40 bytes (cache slots hold
 * it at +0x4 and are allocated and indexed at 0x48 bytes; debug_text_glyph_sheet and
 * default_texture_header are retail ones), so its image word at +0x1C holds a guest address
 * (guest.h) and the GX object stays the 0x20 bytes at +0x20 that the GX object bridge
 * adapts. The render state render_state_current keeps its retail 0x50 bytes
 * (config/data_layouts.json), so its palette word is +0x4C.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Bit 31 of the texture flags selects mipmaps. Bit 30 marks an embedded palette:
 * format 9 uses TLUT slot tlut_embedded_256_slot and, when texture_palette_upload_on allows the upload, a
 * 256-entry TLUT and a 0x200-byte image prefix; other formats slot tlut_embedded_16_slot, 16
 * entries and 0x20 bytes. Bit 15 selects an external palette slot (format 9:
 * tlut_external_256_base + palette / 16, else tlut_external_16_base + palette). Otherwise the plain
 * initializer is used. Mipmapped textures take their max LOD from the width (8 ..
 * 1024; others leave it unassigned, as retail); min and mag filters follow the
 * current filter mode; LOD, bias, clamp, edge LOD and anisotropy are applied and the
 * object loaded into `unit`.
 */

static inline void initialize_texture(TextureImage *texture, GXTexObj *object, u32 mipmap)
{
    if (texture->flags_18 & 0x40000000) {
        GXTlutObj palette;
        u32 prefix = 0;
        u32 slot;
        if ((u8)texture->format_00 == 9) {
            slot = tlut_embedded_256_slot;
            if (texture_palette_upload_on) {
                prefix = 0x200;
                fn_802504F8(&palette, HOST(texture->data_1C), texture->palette_format_08, 256);
                fn_80250540(&palette, slot);
            }
        } else {
            slot = tlut_embedded_16_slot;
            if (texture_palette_upload_on) {
                prefix = 0x20;
                fn_802504F8(&palette, HOST(texture->data_1C), texture->palette_format_08, 16);
                fn_80250540(&palette, slot);
            }
        }
        fn_80250044(object, (u8 *)HOST(texture->data_1C) + prefix, texture->width_0C, texture->height_10,
            texture->format_00 & 255, render_state_current.wrap_s, render_state_current.wrap_t, mipmap, slot);
    } else if (texture->flags_18 & 0x8000) {
        u32 slot;
        if ((u8)texture->format_00 == 9)
            slot = tlut_external_256_base + (render_state_current.palette_4C >> 4);
        else
            slot = tlut_external_16_base + render_state_current.palette_4C;
        fn_80250044(object, HOST(texture->data_1C), texture->width_0C, texture->height_10,
            texture->format_00 & 255, render_state_current.wrap_s, render_state_current.wrap_t, mipmap, slot);
    } else {
        fn_8024FDD0(object, HOST(texture->data_1C), texture->width_0C, texture->height_10,
            texture->format_00 & 255, render_state_current.wrap_s, render_state_current.wrap_t, mipmap);
    }
}

void render_texture_init_gx_object(TextureImage *texture, u32 unit)
{
    GXTexObj *object = &texture->object_20;
    s32 mipmap = (u8)(texture->flags_18 >> 31);
    float min_lod, max_lod;
    initialize_texture(texture, object, mipmap);
    if (mipmap) {
        /* Retail leaves max_lod unassigned for unsupported mipmapped widths. */
        switch (texture->width_0C) {
        case 8: max_lod = 3.0f; break;
        case 16: max_lod = 4.0f; break;
        case 32: max_lod = 5.0f; break;
        case 64: max_lod = 6.0f; break;
        case 128: max_lod = 7.0f; break;
        case 256: max_lod = 8.0f; break;
        case 512: max_lod = 9.0f; break;
        case 1024: max_lod = 10.0f; break;
        }
        min_lod = 0.0f;
    } else {
        min_lod = max_lod = 0.0f;
    }
    if (mipmap) {
        if (texture->flags_18 & 0x40000000) {
            switch (render_state_current.filter) {
            case 0: render_state_current.min_filter = 2; render_state_current.mag_filter = 0; break;
            case 0x2000: render_state_current.min_filter = 3; render_state_current.mag_filter = 1; break;
            case 0x4000: render_state_current.min_filter = 2; render_state_current.mag_filter = 1; break;
            case 0x6000: render_state_current.min_filter = 3; render_state_current.mag_filter = 1; break;
            }
        } else {
            switch (render_state_current.filter) {
            case 0: render_state_current.min_filter = 2; render_state_current.mag_filter = 0; break;
            case 0x2000: render_state_current.min_filter = 3; render_state_current.mag_filter = 1; break;
            case 0x4000: render_state_current.min_filter = 4; render_state_current.mag_filter = 1; break;
            case 0x6000: render_state_current.min_filter = 5; render_state_current.mag_filter = 1; break;
            }
        }
    } else {
        switch (render_state_current.filter) {
        case 0: render_state_current.min_filter = 0; render_state_current.mag_filter = 0; break;
        case 0x2000: render_state_current.min_filter = 1; render_state_current.mag_filter = 1; break;
        case 0x4000: render_state_current.min_filter = 0; render_state_current.mag_filter = 0; break;
        case 0x6000: render_state_current.min_filter = 0; render_state_current.mag_filter = 0; break;
        }
    }
    fn_8025008C(object, render_state_current.min_filter, render_state_current.mag_filter,
        min_lod, max_lod, render_state_current.lod_bias, render_state_current.bias_clamp,
        render_state_current.edge_lod, render_state_current.anisotropy);
    fn_802504A4(object, unit);
}
