/*
 * texture_load: loading the entries of a texture list into the texture cache.
 *
 * texture_list_load_all loads every entry of a list, each by what its flags say it is: a
 * texture that already exists under a key (texture_list_load_by_key), one described without an
 * image (texture_list_load_descriptor), an image in memory (texture_list_load_from_memory), or a .gvr file read through
 * the stream reader (texture_list_load_gvr, stream.c). The cache is engine/render/texture.c.
 */

#include "guest.h"
#include "texture_data.h"
#include "render_texture.h"

typedef signed int s32;

typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;

typedef struct TextureListLoadAllUnkEntry {
    u32 field_0;
    u32 field_4;
    u32 field_8;
} TextureListLoadAllUnkEntry;

typedef struct TextureListLoadAllUnk {
    GuestPtr entries;
    u32 count;
} TextureListLoadAllUnk;

typedef s32 (*TextureListLoadAllHandler)(TextureListLoadAllUnk*, u32);

typedef struct TextureListLoadByKeyUnkEntry {
    GuestPtr field_0;
    u32 field_4;
    u32 field_8;
} TextureListLoadByKeyUnkEntry;

typedef struct TextureListLoadByKeyUnkSlot {
    u32 field_0;
    unsigned char pad_04[0x44];
} TextureListLoadByKeyUnkSlot;

typedef struct TextureListLoadByKeyUnkNode {
    u32 field_0;
    u32 field_4;
    u32 field_8;
    GuestPtr field_C;
    u32 field_10;
    u32 field_14;
} TextureListLoadByKeyUnkNode;

typedef struct TextureListLoadDescriptorUnkResource {
    u32 field_0;
    u32 field_4;
    u32 field_8;
    u32 field_C;
    u32 field_10;
    u32 field_14;
} TextureListLoadDescriptorUnkResource;

typedef struct TextureListLoadFromMemoryUnkResource {
    GuestPtr field_0;
    u32 field_4;
    u32 field_8;
    u32 field_C;
    u32 field_10;
    u32 field_14;
} TextureListLoadFromMemoryUnkResource;

typedef struct TextureListLoadGvrUnkCacheResource {
    u8 pad_0[0x18];
    u32 field_18;
    u8 pad_1C[4];
    GuestPtr field_20;
} TextureListLoadGvrUnkCacheResource;

typedef struct TextureListLoadGvrUnkCacheEntry {
    u8 pad_0[0xC];
    GuestPtr field_C;
    u8 pad_10[8];
} TextureListLoadGvrUnkCacheEntry;

_Static_assert(sizeof(TextureListLoadAllUnkEntry) == 0xC, "texture name records are 12 bytes");
_Static_assert(sizeof(TextureListLoadAllUnk) == 8, "texture lists are 8 bytes");
_Static_assert(sizeof(TextureListLoadByKeyUnkEntry) == 0xC, "texture name records are 12 bytes");
_Static_assert(sizeof(TextureListLoadByKeyUnkSlot) == 0x48, "cache slots are 0x48 bytes");
_Static_assert(sizeof(TextureListLoadByKeyUnkNode) == 0x18, "cache records are 0x18 bytes");
_Static_assert(sizeof(TextureListLoadFromMemoryUnkResource) == 0x18, "the descriptor's first 0x18 bytes keep their retail offsets");
_Static_assert(sizeof(TextureListLoadGvrUnkCacheResource) == 0x24, "the slot's image word is at +0x20");
_Static_assert(sizeof(TextureListLoadGvrUnkCacheEntry) == 0x18, "cache records are 0x18 bytes");

extern char texture_file_directory[];
extern TextureListLoadAllHandler texture_list_handlers[];
extern s32 texture_cache_error[];
extern s32 texture_stream_buffer_size;
extern s32 texture_stream_buffer;
extern u32 render_texture_live_count;
extern TextureListLoadGvrUnkCacheEntry* texture_record_table;
extern const char gvr_path_suffix_a[5];
extern const char gvr_path_suffix_b[5];

extern s32 stream_file_read_waiting(void* destination, u32 size);
extern void stream_file_close(void);
extern s32 stream_file_open(char* path);
extern s32 stream_file_length(u32* out_value);
extern char* fn_8025F0B0(char* dst, const char* src);
extern char* fn_8025F120(char* dst, const char* src);
extern s32 render_texture_resolve_shared_entry(TextureListLoadAllUnk* table, u32 resource_index, u32* output, u32* output_mode);
extern char* render_texture_file_name(char* dst, void* resource, const char* suffix);
extern s32 render_texture_take_free_record(TextureListLoadByKeyUnkNode** out_record, TextureListLoadByKeyUnkSlot** slot);
extern void* render_texture_walk_to_header(TextureHeader* header, u32* id, void* stream);
extern s32 render_texture_bind_record_to_entry(TextureListLoadAllUnk* object, u32 binding_index, u32 owner, u32 mode, TextureHeader* texture, s32* out_index);
extern void render_texture_release_record_by_index(s32 index);
extern s32 render_texture_copy_texels_to_slot(s32 record_index, void* input);
extern void render_texture_bind_record_to_entry_wrapper(TextureListLoadAllUnk* object, u32 record_index, s32 resource_index);
extern s32 render_texture_acquire_record(u32 owner, u32 mode, unsigned char kind_wide, s32* out_index);
extern void render_texture_clear_error(TextureListLoadAllUnk* arg0);

void texture_load_stream_buffer(s32* out_a4, s32* out_a0);
s32 texture_list_load_all(TextureListLoadAllUnk* textures);
s32 texture_list_load_by_key(TextureListLoadAllUnk* textures, u32 entry_index);
s32 texture_list_load_descriptor(TextureListLoadAllUnk* textures, u32 entry_index);
s32 texture_list_load_from_memory(TextureListLoadAllUnk* textures, u32 entry_index);
s32 texture_list_load_gvr(TextureListLoadAllUnk* textures, u32 entry_index);

/* --- 0x80007514: the stream buffer and its size --- */

/* Returns the DVD stream buffer pointer (texture_stream_buffer) and its capacity
   (texture_stream_buffer_size), as used by texture_list_load_gvr. */
void texture_load_stream_buffer(s32* out_a4, s32* out_a0) {
    *out_a0 = texture_stream_buffer_size;
    *out_a4 = texture_stream_buffer;
}

/* --- 0x80007528: load every entry of a texture list --- */

/*
 * Departure from the decomp: the
 * list keeps its retail layout {entries, count}, so its entry word holds a guest
 * address (guest.h); a host pointer would move the count, and lists live in model
 * files and retail-layout records. The entries are the retail 12-byte texture name
 * records.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * An empty list sets error 1 in texture_cache_error and returns -1. Otherwise each entry is
 * handed to the handler its flag bits (field_4 & 0x5C000000) select from
 * texture_list_handlers: 0 the disc image (texture_list_load_gvr), 0x40000000 the in-memory GCIX image
 * (texture_list_load_from_memory), 0x08000000 the descriptor (texture_list_load_descriptor), 0x04000000 texture_list_load_by_key,
 * anything else the descriptor handler. A negative result records the entry index in
 * texture_cache_error[0] and returns -1; otherwise 1.
 */

/* Loads every entry of a resource table through the type handler chosen
   from its flag bits. Returns 1, or -1 with the error block set. */
s32 texture_list_load_all(TextureListLoadAllUnk* textures) {
    u32 i;
    u32 offset;
    u32 type;
    s32 result;
    TextureListLoadAllUnkEntry* entries;

    if (textures->count == 0) {
        /* Error code 1: empty table. */
        texture_cache_error[2] = 1;
        return -1;
    }

    offset = 0;
    for (i = 0; i < textures->count; i++) {
        entries = HOST(textures->entries);
        /* Handler table texture_list_handlers: 0 texture_list_load_gvr (DVD archive), 1 texture_list_load_from_memory
           (in-memory GCIX), 2 texture_list_load_descriptor (descriptor), 3 texture_list_load_by_key. */
        switch (entries[i].field_4 & 0x5C000000) {
            case 0x00000000:
                type = 0;
                break;
            case 0x40000000:
                type = 1;
                break;
            case 0x08000000:
                type = 2;
                break;
            case 0x04000000:
                type = 3;
                break;
            default:
                type = 2;
                break;
        }

        result = texture_list_handlers[type](textures, i);
        if (result < 0) {
            /* Records the failing entry index. */
            texture_cache_error[0] = i;
            return -1;
        }
        offset += sizeof(TextureListLoadAllUnkEntry);
    }

    return 1;
}

/* --- 0x80007640: load a texture list entry that names an existing texture by key --- */

/*
 * Departure from the decomp: the list and its 12-byte name records keep their retail
 * layout (lists live in model files and retail-layout records), as do the cache's
 * 0x18-byte records and 0x48-byte slots (allocated and indexed at retail sizes), so
 * their pointer words hold guest addresses (guest.h); the key travels as a u32
 * (0xFFFFFFFF for none) instead of a void *.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Resolves a shared entry first (render_texture_resolve_shared_entry, which returns early when it handled
 * it). The key is the entry's resource word unless render_texture_resolve_shared_entry gave one. A key with a
 * cache record (render_texture_acquire_record) is done; with none, a free record and slot
 * (render_texture_take_free_record) are linked, the slot takes the key (unless 0xFFFFFFFF), the live count
 * render_texture_live_count is bumped and the record is bound to the entry (render_texture_bind_record_to_entry_wrapper).
 * Returns 1, or -1 when the lookup or allocation fails.
 */

/* Resource type-3 handler (via texture_list_handlers): resolves the entry and, when
   render_texture_acquire_record reports 0, allocates and links a cache node pair to the
   entry's source, then records it. */
s32 texture_list_load_by_key(TextureListLoadAllUnk* textures, u32 entry_index) {
    u32 local18;
    u32 local14;
    s32 local10;
    TextureListLoadByKeyUnkNode* localC;
    TextureListLoadByKeyUnkSlot* local8;
    u32 value;
    s32 result;

    render_texture_clear_error(textures);
    result = render_texture_resolve_shared_entry(textures, entry_index, &local18, &local14);
    if (result != 0) {
        return result;
    }

    value = ((TextureListLoadByKeyUnkEntry*)HOST(textures->entries))[entry_index].field_8;
    /* -1 means no override. */
    if (local18 != 0xFFFFFFFF) {
        value = local18;
    }

    result = render_texture_acquire_record(value, local14, 0, &local10);
    switch (result) {
        case -1:
            return -1;
        case 0:
            local10 = render_texture_take_free_record(&localC, &local8);
            if (local10 < 0) {
                return -1;
            }
            localC->field_C = GUEST(local8);
            if (value != 0xFFFFFFFF) {
                ((TextureListLoadByKeyUnkSlot*)HOST(localC->field_C))->field_0 = value;
            }
            render_texture_live_count++;
            render_texture_bind_record_to_entry_wrapper(textures, entry_index, local10);
            break;
    }

    return 1;
}

/* --- 0x8000775C: load a texture list entry described by a descriptor, with no image --- */

/*
 * Departure from the decomp: the list, its 12-byte name records and the descriptor
 * keep their retail layout (lists live in model files and retail-layout records; the
 * descriptor in retail-layout records), so their pointer words hold guest addresses
 * (guest.h); the cache key travels as a u32 (0xFFFFFFFF for none) instead of a
 * void *.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Resolves a shared entry first (render_texture_resolve_shared_entry, which returns early when it handled
 * it). Otherwise the texture's format, width and height come from the descriptor
 * (+0x4, +0x10, +0x14), the key is the entry's resource word unless render_texture_resolve_shared_entry gave
 * one, and the entry is bound to a cache record (render_texture_bind_record_to_entry), which allocates an
 * empty image for a new one. On success it sets status 6 in texture_cache_error and returns
 * 1; on failure it clears the entry's bound flag and resource word and returns -1.
 */

/* Resource type-2 handler (via texture_list_handlers): creates the entry's cache
   record from its resource descriptor. Returns 1, or -1 after clearing
   the entry's loaded state. */
s32 texture_list_load_descriptor(TextureListLoadAllUnk* textures, u32 entry_index) {
    u32 local10;
    u32 localC;
    TextureHeader local14;
    s32 local8;
    TextureListLoadByKeyUnkEntry* entries;
    TextureListLoadDescriptorUnkResource* resource;
    u32 value;
    s32 result;

    render_texture_clear_error(textures);
    result = render_texture_resolve_shared_entry(textures, entry_index, &local10, &localC);
    if (result != 0) {
        return result;
    }

    entries = HOST(textures->entries);
    resource = HOST(entries[entry_index].field_0);
    local14.width_04 = resource->field_10;
    local14.height_06 = resource->field_14;
    local14.format_00 = resource->field_4;
    value = entries[entry_index].field_8;
    if (local10 != 0xFFFFFFFF) {
        value = local10;
    }

    result = render_texture_bind_record_to_entry(textures, entry_index, value, localC, &local14, &local8);
    if (result >= 0) {
        /* Retail writes status 6 on the success path. */
        texture_cache_error[2] = 6;
        return 1;
    }

    /* Clears flag 0x00200000. */
    entries[entry_index].field_4 &= 0xFFDFFFFF;
    entries[entry_index].field_8 = 0;
    return -1;
}

/* --- 0x8000785C: load a texture list entry from an image in memory --- */

/*
 * Departure from the decomp: the list, its 12-byte name records and the descriptor keep their retail
 * layout, so their pointer words hold guest addresses (guest.h); the image's global
 * index and the cache keys travel as u32s, which retail keeps in pointer-typed
 * locals that render_texture_walk_to_header fills through a u32 pointer; the image's tag is read
 * big-endian (the image's tags stay as their disc bytes, texture_data.h). Where
 * retail compares an unassigned `magic` (both parses failed), the host reads the
 * first word of the descriptor's image, the intent porting rules names.
 * Port rule: preserve retail ABI and data assumptions;
 * "Recovered 2026-09-27 (batch 11)" (texture_list_load_from_memory); Decision 0008.
 *
 * Resolves a shared entry first (render_texture_resolve_shared_entry, which returns early when it handled
 * it). Otherwise it parses the entry's first word as an image (render_texture_walk_to_header); that
 * fails for a descriptor, so it parses the descriptor's image instead and takes its
 * first word as the magic, or with no image at all takes the descriptor's own format
 * and size. Only a "GCIX" image is accepted. The cache key is the image's global
 * index unless render_texture_resolve_shared_entry gave one; the entry is bound to a cache record
 * (render_texture_bind_record_to_entry), and a new record gets the image's texels (render_texture_copy_texels_to_slot), releasing
 * the record when that fails. Returns 1, the shortcut results of render_texture_resolve_shared_entry or
 * render_texture_bind_record_to_entry, or -1.
 */

/* Resource type-1 handler (via texture_list_handlers): validates an in-memory
   'GCIX' image, creates its cache entry and binds the image to it. */
s32 texture_list_load_from_memory(TextureListLoadAllUnk* textures, u32 entry_index) {
    u32 local14;
    u32 local10;
    u32 localC;
    TextureHeader local18;
    s32 local8;
    void* parsed;
    u32 magic;
    s32 result;
    TextureListLoadByKeyUnkEntry* entry;
    TextureListLoadFromMemoryUnkResource* resource;

    render_texture_clear_error(textures);
    result = render_texture_resolve_shared_entry(textures, entry_index, &local10, &localC);
    if (result != 0) {
        return result;
    }

    entry = (TextureListLoadByKeyUnkEntry*)HOST(textures->entries) + entry_index;
    parsed = render_texture_walk_to_header(&local18, &local14, HOST(entry->field_0));
    if (parsed == 0) {
        resource = HOST(entry->field_0);
        parsed = render_texture_walk_to_header(&local18, &local14, HOST(resource->field_0));
        if (parsed == 0) {
            local18.width_04 = resource->field_10;
            local18.height_06 = resource->field_14;
            local18.format_00 = resource->field_4;
            /* Retail bug: `magic` is left unassigned on this path; the host reads
               the descriptor image's first word. */
            parsed = HOST(resource->field_0);
            magic = parsed != 0 ? skies_texture_load_be32(parsed) : 0;
        } else {
            magic = skies_texture_load_be32(HOST(resource->field_0));
        }
    } else {
        /* Retail compares the record's own word, an address, which never matches. */
        magic = entry->field_0;
    }

    /* 'GCIX' */
    if (magic != 0x47434958) {
        goto fail_magic;
    }

    if (local10 != 0xFFFFFFFF) {
        local14 = local10;
    }

    result = render_texture_bind_record_to_entry(textures, entry_index, local14, localC, &local18, &local8);
    if (result != 0) {
        return result;
    }

    result = render_texture_copy_texels_to_slot(local8, parsed);
    if (result >= 0) {
        goto success;
    }

    render_texture_release_record_by_index(local8);
    return -1;

fail_magic:
    return -1;

success:
    return 1;
}

/* --- 0x800079AC: load a texture list entry's image from its .gvr file through the stream reader --- */

/*
 * Departure from the decomp: the list, its 12-byte name records and the
 * cache's 0x18-byte records keep their retail layout (model files, retail-layout
 * records, a table allocated and indexed at 0x18 bytes), so their pointer words hold
 * guest addresses (guest.h), as does the slot's image word; the slot's buffer size is
 * a u32. The 0x20-byte header read into the stream buffer is put into host byte order
 * before it is parsed (texture_data.h), and its tag read big-endian; the texels are
 * read straight into the image and stay big-endian. The image's global index and the
 * cache keys travel as u32s. The stream buffer's address comes back as the 4-byte
 * word retail keeps it in (texture_stream_buffer, texture_load_stream_buffer), so it is a guest address.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; plan section 5.3.
 *
 * Resolves a shared entry first (render_texture_resolve_shared_entry, which returns early when it handled
 * it). Otherwise it opens the entry's file under texture_file_directory with the suffix
 * gvr_path_suffix_a, else gvr_path_suffix_b (error 2 when neither opens), checks that the stream
 * buffer holds the file, reads its first 0x20 bytes (error 5), parses them
 * (render_texture_walk_to_header) and accepts only a "GCIX" image. The key is the image's global index
 * unless render_texture_resolve_shared_entry gave one; the entry is bound to a cache record (render_texture_bind_record_to_entry) and
 * the rest of the file is read into the record's image. A failed read releases the
 * record, clears the entry's bound flag and resource word and sets error 8. Returns
 * 1 or -1 (or render_texture_bind_record_to_entry's result for an existing record).
 */

s32 texture_list_load_gvr(TextureListLoadAllUnk* textures, u32 entry_index) {
    u32 local20;
    u32 local1C;
    u32 local18;
    u32 local14;
    s32 local10;
    u32 buffer;
    void* localC;
    s32 local8;
    TextureHeader local24;
    char path_b[0x100];
    char path_a[0x100];
    TextureListLoadGvrUnkCacheResource* resource;
    TextureListLoadByKeyUnkEntry* entries;
    s32 result;

    render_texture_clear_error(textures);
    result = render_texture_resolve_shared_entry(textures, entry_index, &local18, &local14);
    if (result != 0) {
        return result;
    }

    entries = HOST(textures->entries);
    render_texture_file_name(path_a, HOST(entries[entry_index].field_0), gvr_path_suffix_a);
    fn_8025F120(path_b, texture_file_directory);
    fn_8025F0B0(path_b, path_a);
    if (stream_file_open(path_b) < 0) {
        render_texture_file_name(path_a, HOST(entries[entry_index].field_0), gvr_path_suffix_b);
        fn_8025F120(path_b, texture_file_directory);
        fn_8025F0B0(path_b, path_a);
        if (stream_file_open(path_b) < 0) {
            texture_cache_error[2] = 2;
            return -1;
        }
    }

    stream_file_length(&local20);
    texture_load_stream_buffer(&buffer, &local8);
    localC = HOST(buffer);
    if (local8 < (s32)local20) {
        stream_file_close();
        return -1;
    }

    if (stream_file_read_waiting(localC, 0x20) < 0) {
        stream_file_close();
        texture_cache_error[2] = 5;
        return -1;
    }

    skies_texture_image_to_host(localC);
    if (render_texture_walk_to_header(&local24, &local1C, localC) == 0) {
        return -1;
    }

    if (skies_texture_load_be32(localC) != 0x47434958) {
        goto fail_magic;
    }

    if (local18 != 0xFFFFFFFF) {
        local1C = local18;
    }

    result = render_texture_bind_record_to_entry(textures, entry_index, local1C, local14, &local24, &local10);
    if (result != 0) {
        return result;
    }

    resource = HOST(texture_record_table[local10].field_C);
    if (stream_file_read_waiting(HOST(resource->field_20), resource->field_18) >= 0) {
        goto success;
    }
    stream_file_close();
    render_texture_release_record_by_index(local10);
    entries[entry_index].field_4 &= 0xFFDFFFFF;
    entries[entry_index].field_8 = 0;
    texture_cache_error[2] = 8;
    return -1;

success:
    stream_file_close();
    goto return_one;

fail_magic:
    return -1;

return_one:
    return 1;
}
