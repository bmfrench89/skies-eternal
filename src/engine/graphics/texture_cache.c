/*
 * texture_cache: registering textures with the texture cache.
 *
 * The cache itself is engine/render/texture.c (records texture_cache_records, 0x400 of them,
 * each one image under one palette; render_texture.h). This source is the game's
 * side of it: texture_cache_register_list registers a texture list, loading each file once and
 * counting references after that, and texture_cache_release_list releases one; texture_cache_register_archive_texture and
 * texture_cache_release_archive do the same for the textures of a model file's archive.
 * texture_cache_register_gvr registers one GVR image. Loaded files are remembered by name in the
 * list loaded_texture_list. texture_cache_create_empty makes a record with an empty image (the capture
 * texture), texture_cache_find_record finds a record by texture id, texture_cache_clear_record clears one, and
 * texture_cache_release_all_but_capture releases everything but the capture texture.
 */

#include "guest.h"
#include "render_texture.h"
#include "texture_data.h"

typedef unsigned short u16;

typedef unsigned int u32;
typedef signed int s32;
typedef unsigned char u8;
typedef signed char s8;

typedef struct ArchiveHeader { u8 unknown[0x10]; u32 offset; } ArchiveHeader;

/* A loaded texture file (the list loaded_texture_list, loaded_texture_count long): the 0x2C bytes of
 * its archive entry or of its name and list entry, a reference count and the link. */
typedef struct LoadedTexture {
    s8 name_00[0x20];           /* the file name, lower case */
    TextureName entry_20;
    s32 references_2C;
    struct LoadedTexture *next_30;
} LoadedTexture;

typedef struct TextureFile {
    u8 pad_00[0x44];
    s32 count_44;
    u8 pad_48[0x0C];
    u32 size_54;
} TextureFile;

typedef struct NamedEntry {
    s8 name_00[0x20];
    TextureName entry_20;
} NamedEntry;

typedef struct ArchiveEntry {
    s8 name_00[0x20];
    u8 registration_20[8];
    s32 size_28;
} ArchiveEntry;

typedef struct TextureArchive {
    u8 pad_00[0x10];
    u32 offset_10;
} TextureArchive;

typedef struct ArenaHeader {
    GuestPtr value_00;
    u32 size_04;
    u8 pad_08[0x18];
} ArenaHeader;

typedef struct ImageDescriptor {
    GuestPtr field_00;
    s32 field_04;
    char pad_08[8];
    s32 field_10;
    s32 field_14;
    char pad_18[0x2C];
} ImageDescriptor;

typedef struct ImageChunk {
    char pad_00[8];
    s32 field_08;
    u16 field_0c;
    u16 field_0e;
    u8 field_10[1];
} ImageChunk;

_Static_assert(sizeof(LoadedTexture) == 0x38, "list nodes keep the archive entry's 0x2C bytes, refs at +0x2C, the link at +0x30");
_Static_assert(sizeof(NamedEntry) == 0x2C, "the node image is the archive entry's 0x2C bytes");
_Static_assert(sizeof(ArchiveEntry) == 0x2C, "archive entries are 0x2C bytes");
_Static_assert(sizeof(ArenaHeader) == 0x20, "arena node header is 0x20 bytes");
_Static_assert(sizeof(ImageDescriptor) == 0x44, "texture descriptor is 0x44 bytes");

/* src/host/log.c; level 3 is SKIES_LOG_ERROR (platform.h). */
extern void skies_log(int level, const char *module, const char *format, ...);
extern const char texture_list_skip_name[];
extern const char texture_list_replacement_name[];
extern TextureRecord *texture_cache_records;
extern s32 text_heap;
extern s32 texture_cache_found_index;
extern s32 texture_serial;
extern s32 loaded_texture_count;
extern LoadedTexture *loaded_texture_list;
extern s32 render_texture_live_count;
extern const char texture_name_suffix[5];
extern const char texture_file_magic[5];
extern const char texture_file_inner_magic[5];

extern void heap_free(s32 heap_index, void *allocation);
extern void *heap_allocate_zeroed(s32 heap_index, u32 size);
extern s32 texture_list_load_all(TextureList *);
extern void file_path_join_or_split(char *path, char *parent, s8 *basename);
extern s32 file_load_into_buffer_waiting(TextureFile *owner, void *buffer, u32 size);
extern void stepped_loader_release_forward(TextureFile *owner);
extern TextureFile *file_open_forward(const s8 *path);
extern void debug_print_compiled_out(const char *format, ...);
extern void string_to_lower(char *name);
extern void *words_copy_block(void *dst, const void *src, u32 count);
extern s32 string_compare_no_case(const void *left, const void *right);
extern void arena_free_list0_clone(void *buffer);
extern void *arena_allocate_tracked(u32 size);
extern s8 *fn_8025ED74(s8 *str, const char *substr);
extern s32 fn_8025EF48(const char *left, const char *right, u32 count);
extern s8 *fn_8025F120(s8 *dst, const char *src);
extern s32 render_texture_release_list(TextureList *);
extern void render_texture_release_all_slots(void);
extern s32 render_texture_release_by_key(u32 owner);
extern void render_texture_fill_name(TextureName *, void *, s32, s32);
extern void render_texture_fill_descriptor(ImageDescriptor *, void *, s32, s32, s32);
extern void render_texture_pack_hardware_words(TextureRecord *record);
extern s32 render_texture_take_free_record(TextureRecord **record, TextureSlot **slot);
extern s32 render_texture_free_slot_image(TextureRecord *state);
extern s32 render_texture_build_new_record(TextureRecord *record, TextureHeader *args);

TextureRecord *texture_cache_create_empty(u32 id, int format_wide, int width_wide, int height_wide);
s32 texture_cache_release_archive(ArchiveHeader *list, s32 force);
s32 texture_cache_release_list(TextureList *table, s32 force);
s32 texture_cache_register_list(TextureList *table);
s32 texture_cache_register_archive_texture(s32 index, TextureArchive *archive);
extern void skies_language_word_pictures(void *archive);
extern int skies_far_land_running(void); /* src/features/worldmap/far_land.c */
s32 texture_cache_register_gvr(TextureName *name_record, s32 owner, ImageChunk *file_data);
s32 texture_cache_next_serial(void);
void *texture_cache_find_record(u32 id);
void texture_cache_reset_and_free_list(void);
void texture_cache_free_loaded_list(void);
void texture_cache_release_all_but_capture(void);
void texture_cache_reset(int unused);
void texture_cache_clear_record(TextureRecord *state);

/* --- 0x80227268: create a texture cache entry with an empty image --- */

/*
 * Departure from the decomp: the cache's 0x18-byte records keep their retail layout (the table is
 * allocated and indexed at 0x18 bytes), so a record's slot word holds a guest address
 * (guest.h).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Returns null for ids above 0xFFFFFFEF. A record whose slot already holds `id` gets
 * its and its slot's references bumped and is returned. Otherwise a free record and
 * slot (render_texture_take_free_record) get a texture of the given format, width and height with its
 * image allocated (render_texture_build_new_record; on failure both are cleared and null returned), the
 * id (unless 0xFFFFFFFF), no palette mode, single references, and the live count
 * render_texture_live_count is bumped. Returns the record.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

TextureRecord *texture_cache_create_empty(u32 id, int format_wide, int width_wide, int height_wide) {
    /* skies: narrowed on entry, as on PowerPC */
    u16 format = (u16)format_wide;
    u16 width = (u16)width_wide;
    u16 height = (u16)height_wide;
    TextureRecord *record;
    TextureSlot *slot;
    TextureHeader args;
    s32 i;

    if (id > 0xFFFFFFEFU) {
        return 0;
    }

    record = texture_cache_records;
    for (i = 0; i < 0x400; i++, record++) {
        slot = HOST(record->slot_0C);

        if (slot != 0 && slot->key_00 == id) {
            record->references_10++;
            slot->references_44++;
            return record;
        }
    }

    if (render_texture_take_free_record(&record, &slot) == -1) {
        return 0;
    }

    record->slot_0C = GUEST(slot);
    args.format_00 = format;
    args.width_04 = width;
    args.height_06 = height;
    if (render_texture_build_new_record(record, &args) == -1) {
        texture_cache_clear_record(record);
        return 0;
    }

    if (id != 0xFFFFFFFFU) {
        slot->key_00 = id;
    }
    render_texture_pack_hardware_words(record);
    record->palette_08 = -1;
    slot->references_44 = 1;
    record->references_10 = 1;
    render_texture_live_count++;
    return record;
}

/* --- 0x802273E0: release the textures of a model file's texture archive --- */

/*
 * Departure from the decomp: the archive's table is reached by host pointer arithmetic on the
 * file base instead of through a u32 (texture_cache_register_archive_texture put it into host byte order when
 * the file was loaded); the node's 12-byte texture name record keeps its retail
 * layout, so its record word holds a guest address (guest.h), as does the cache
 * record's slot word; the one-entry list handed to render_texture_release_list is a retail-layout list
 * (record address, count 1) instead of two pointers. Nodes are 0x38 bytes with the
 * host link at +0x30 (texture_cache_register_archive_texture), and the heap index text_heap is a 4-byte int.
 * Port rule: preserve retail ABI and data assumptions and "Retail bugs the port
 * must handle" (texture_cache_release_archive); Decision 0008.
 *
 * Returns -1 for a null file. For each 0x2C-byte entry of the table at file + 0x10's
 * offset, the node of the loaded-resource list loaded_texture_list with the entry's name is
 * found; when its cache record has a slot it is released: without `force` a record
 * with more than one reference loses one (and its slot one), otherwise the node is
 * removed; with `force` both counts are set to 1 and the node removed. Removal
 * releases the node's binding (render_texture_release_list) and unlinks and frees the node
 * (loaded_texture_count drops); a failed release makes the result -1. Retail releases from the
 * node after freeing it and then clears its name, data and record words (porting rules:
 * "a port must copy first"); here the release reads the live node and the clears,
 * which land in freed memory, are dropped. Returns 1 otherwise.
 */

static inline LoadedTexture *find(s8 *name) {
    LoadedTexture *node;
    node = loaded_texture_list;
    if (node == 0) return 0;
    while (node != 0) {
        if (string_compare_no_case(node, name) == 0) return node;
        node = node->next_30;
    }
    return 0;
}
static inline LoadedTexture *lookup(void *data) {
    s8 *name = (s8 *)data;
    return find(name);
}
static inline s32 unlink(s8 *name) {
    LoadedTexture *node;
    LoadedTexture **link;
    node = loaded_texture_list;
    link = &loaded_texture_list;
    while (node != 0) {
        if (string_compare_no_case(node, name) == 0) break;
        link = &node->next_30;
        node = node->next_30;
    }
    if (node == 0) return 0;
    *link = node->next_30;
    heap_free(text_heap, node);
    return 1;
}
s32 texture_cache_release_archive(ArchiveHeader *list, s32 force) {
    TextureList request;
    u8 *entry;
    u32 index;
    s32 result;
    u32 *base;
    LoadedTexture *node;
    TextureRecord *record;
    s32 removed;
    if (list == 0) return -1;
    base = (u32 *)((u8 *)list + list->offset);
    request.count_04 = 1;
    result = 1;
    index = 0;
    entry = (u8 *)(base + 1);
    for (; index < *base; entry += 0x2C, index++) {
        node = lookup(entry);
        if (node != 0) {
            TextureName *resource = &node->entry_20;
            request.names_00 = GUEST(resource);
            record = HOST(resource->record_08);
            if (record->slot_0C != 0) {
                removed = 0;
                if (force == 0) {
                    if ((s32)record->references_10 > 1) {
                        record->references_10--;
                        ((TextureSlot *)HOST(record->slot_0C))->references_44--;
                    } else removed = 1;
                } else {
                    record->references_10 = 1;
                    ((TextureSlot *)HOST(record->slot_0C))->references_44 = 1;
                    removed = 1;
                }
                if (removed != 0) {
                    /* Retail unlinks (and frees) the node first and then releases and
                     * clears the freed node's resource; porting rules asks the port to
                     * work on it while it is live. The release reads only the
                     * resource and unlink only the links, so the release comes first,
                     * and the clears of the freed node, which nothing reads, go. */
                    s32 released = render_texture_release_list(&request);

                    if (unlink((s8 *)entry) == 1) loaded_texture_count--;
                    if (released == -1) result = -1;
                }
            }
        }
    }
    return result;
}

/* --- 0x802275A4: release a texture list's images --- */

/*
 * Departure from the decomp: the list
 * and its 12-byte name records keep their retail layout (model files carry them and
 * callers embed them in retail-layout records; this unit steps through them at 0xC),
 * so the list's entry word and the records' name and resource words hold guest
 * addresses (guest.h), as does the cache record's slot word. The one-entry list
 * handed to render_texture_release_list is a retail-layout list (entry address, count 1) instead of
 * two pointers. Nodes are 0x38 bytes with the host link at +0x30 (texture_cache_register_archive_texture), and
 * the heap index text_heap is a 4-byte int.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Returns -1 for a null or empty list, or one whose first entry has no record. For
 * each entry with a name, the name up to its '.' (at most 32 bytes), lowercased, is
 * the resource name. An entry whose record has a slot is released: without `force`
 * a record with more than one reference loses one (and its slot one), otherwise the
 * node of that name is unlinked and freed; with `force` the node is unlinked and,
 * when it was found, both counts are set to 1. A removed entry's binding is released
 * (render_texture_release_list) and its name, flags and record cleared; a failed release makes the
 * result -1. Returns 1 otherwise.
 */

static inline s32 texture_cache_release_list_unlink(s8 *name)
{
    LoadedTexture *node;
    LoadedTexture **link;

    node = loaded_texture_list;
    link = &loaded_texture_list;
    while (node != 0) {
        if (string_compare_no_case(node, name) == 0) {
            break;
        }
        link = &node->next_30;
        node = node->next_30;
    }
    if (node == 0) {
        return 0;
    }
    *link = node->next_30;
    heap_free(text_heap, node);
    return 1;
}

s32 texture_cache_release_list(TextureList *table, s32 force)
{
    TextureList request;
    TextureName *entry;
    s8 name[0x28];
    s32 offset;
    u32 i;
    s32 result;
    TextureRecord *resource;
    s32 removed;
    s8 *destination;
    s32 c;
    s32 length;
    u8 *source;

    if (table == 0 || table->count_04 == 0 || table->names_00 == 0 ||
        ((TextureName *)HOST(table->names_00))->record_08 == 0) {
        return -1;
    }
    result = 1;
    request.count_04 = 1;
    i = 0;
    offset = 0;
    for (; i < table->count_04; i++) {
        entry = (TextureName *)((u8 *)HOST(table->names_00) + offset);
        request.names_00 = GUEST(entry);
        source = HOST(entry->name_00);
        if (source != 0) {
            destination = name;
            length = 0;
            while ((c = *source) != '.' && (s8)c != '\0' && length < 0x20) {
                *destination++ = c;
                length++;
                source++;
            }
            name[length] = '\0';
            string_to_lower((char *)name);
            resource = HOST(entry->record_08);
            if (resource != 0 && resource->slot_0C != 0) {
                removed = 0;
                if (force == 0) {
                    if ((s32)resource->references_10 > 1) {
                        resource->references_10--;
                        ((TextureSlot *)HOST(resource->slot_0C))->references_44--;
                    } else {
                        if (texture_cache_release_list_unlink(name) == 1) {
                            loaded_texture_count--;
                        }
                        removed = 1;
                    }
                } else {
                    if (texture_cache_release_list_unlink(name) == 1) {
                        resource->references_10 = 1;
                        ((TextureSlot *)HOST(resource->slot_0C))->references_44 = 1;
                        loaded_texture_count--;
                        removed = 1;
                    }
                }
                if (removed != 0) {
                    if (render_texture_release_list(&request) == -1) {
                        result = -1;
                    } else {
                        entry->name_00 = 0;
                        entry->flags_04 = 0;
                        entry->record_08 = 0;
                    }
                }
            }
        }
        offset += 0xC;
    }
    return result;
}

/* --- 0x80227810: register a texture list --- */

/*
 * Departure from the decomp: the list and its 12-byte name records keep their retail
 * layout (model files carry them, model_file_relocate_texture_list relocates them in place, and callers
 * embed them in retail-layout records), so the list's entry word and the records'
 * name and resource words hold guest addresses (guest.h), as do the cache record's
 * slot word and the node's copy of the name record. The node is 0x38 bytes with a
 * host link at +0x30, the host layout every unit of the node list uses
 * (texture_cache_register_archive_texture). The heap index text_heap is a 4-byte int. The images are put
 * into host byte order by the registration (texture_cache_register_gvr).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Returns -1 for a null or empty list. For each entry: a node of the loaded-resource
 * list loaded_texture_list with the entry's name gives the entry its flags and cache record,
 * whose and whose slot's references are bumped. Otherwise, unless a node already
 * matches the entry's record, flags and name, the file is loaded: the base name
 * (file_path_join_or_split), lowercased, gets ".gvr" appended when missing ("ts000899" becomes
 * "/ts000899.gvr"), the loader is opened (file_open_forward), the id is the entry's resource
 * word when its flags are set or else the next serial texture_serial, the whole file
 * is read, a "GCIX" header is skipped (to a "GVRT" at +0x10, else by 0xC), the image
 * is registered (texture_cache_register_gvr) and the buffer freed. The entry's name is restored,
 * a node holding the base name and the entry is pushed on the list, and the loader
 * is released. Returns 1 unless a registration failed (-1).
 */

static inline LoadedTexture *texture_cache_register_list_find_by_name(char *name)
{
    LoadedTexture *node;

    node = loaded_texture_list;
    if (node == 0) {
        return 0;
    }
    while (node != 0) {
        if (string_compare_no_case(node->name_00, name) == 0) {
            return node;
        }
        node = node->next_30;
    }
    return 0;
}

static inline LoadedTexture *texture_cache_register_list_find_by_fields(TextureName *entry)
{
    LoadedTexture *node;

    node = loaded_texture_list;
    if (node == 0) {
        return 0;
    }
    while (node != 0) {
        if (entry->record_08 == node->entry_20.record_08 && entry->flags_04 == node->entry_20.flags_04 &&
            string_compare_no_case(HOST(entry->name_00), HOST(node->entry_20.name_00)) == 0) {
            return node;
        }
        node = node->next_30;
    }
    return 0;
}

static inline s32 texture_cache_register_list_load_entry(TextureName *entry, TextureFile *owner, s32 id)
{
    u8 *buffer;
    u32 size;
    u8 *data;

    size = owner->size_54;
    buffer = arena_allocate_tracked(size);
    file_load_into_buffer_waiting(owner, buffer, size);
    if (fn_8025EF48((char *)buffer, texture_file_magic, 4) == 0) {
        if (fn_8025EF48((char *)buffer + 0x10, texture_file_inner_magic, 4) == 0) {
            data = buffer + 0x10;
        } else {
            data = buffer + 0x0C;
        }
    } else {
        data = buffer;
    }
    id = texture_cache_register_gvr(entry, id, data);
    arena_free_list0_clone(buffer);
    return id;
}

/*
 * texture_cache_register_list: registers a texture list's images, loading each from its .gvr file.
 *
 * Game: loads the textures a model or screen needs ("ts000899" -> "/ts000899.gvr").
 * In: table, the texture list (retail layout; entry, name and resource words as guest
 *   addresses).
 * Out: 1, -1 for a null or empty list or a failed registration.
 * Side effects: reuses a loaded node of loaded_texture_list by name (bumping references), or loads
 *   the file, skips a GCIX header, registers the image in host byte order (texture_cache_register_gvr) and
 *   pushes a 0x38-byte node; takes serials from texture_serial.
 * Confirmed: read from code; planned as phase 3's texture registration
 *   (the development notes). Override since the milestone 2 import (PR #44).
 */
s32 texture_cache_register_list(TextureList *table)
{
    NamedEntry image;
    TextureName *entry;
    TextureName *saved;
    u32 i;
    s32 result;
    LoadedTexture *node;
    GuestPtr source;
    s32 id;
    TextureFile *owner;
    s8 *tail;
    s32 status;
    TextureRecord *resource;

    if (table == 0 || table->count_04 == 0) {
        return -1;
    }
    entry = HOST(table->names_00);
    saved = &image.entry_20;
    result = 1;
    for (i = 0; i < table->count_04; entry++, i++) {
        node = texture_cache_register_list_find_by_name(HOST(entry->name_00));
        if (node != 0) {
            entry->flags_04 = node->entry_20.flags_04;
            entry->record_08 = node->entry_20.record_08;
            resource = HOST(entry->record_08);
            resource->references_10++;
            ((TextureSlot *)HOST(resource->slot_0C))->references_44++;
        } else {
            node = texture_cache_register_list_find_by_fields(entry);
            if (node == 0) {
                file_path_join_or_split(HOST(entry->name_00), 0, image.name_00);
                string_to_lower(image.name_00);
                tail = fn_8025ED74(image.name_00, texture_name_suffix);
                if (tail == 0) {
                    for (tail = image.name_00; *tail != '\0'; tail++) {
                    }
                    fn_8025F120(tail, texture_name_suffix);
                }
                if (fn_8025ED74(image.name_00, texture_list_skip_name) != 0) {
                    fn_8025F120(image.name_00, texture_list_replacement_name);
                }
                owner = file_open_forward(image.name_00);
                if (entry->flags_04 != 0) {
                    id = (s32)entry->record_08;
                } else {
                    id = texture_serial;
                    texture_serial++;
                }
                *tail = '\0';
                source = entry->name_00;
                status = texture_cache_register_list_load_entry(entry, owner, id);
                if (status == -1) {
                    result = -1;
                }
                entry->name_00 = source;
                words_copy_block(saved, entry, 0x0C);
                node = heap_allocate_zeroed(text_heap, sizeof(LoadedTexture));
                node->next_30 = loaded_texture_list;
                loaded_texture_list = node;
                words_copy_block(loaded_texture_list, &image, 0x2C);
                string_to_lower(loaded_texture_list->name_00);
                loaded_texture_count++;
                stepped_loader_release_forward(owner);
            }
        }
    }
    return result;
}

/* --- 0x80227AF0: register one texture of a model file's texture archive --- */

/*
 * Departure from the decomp: the archive's table is put into host byte order when entry 0 is
 * registered, the first time any unit reads it (texture_data.h); the table and the
 * entry data are reached by host pointer arithmetic on the archive base instead of
 * through a u32; the node's texture name record keeps its retail 12 bytes, so the
 * resource word at +0x28 holds a guest address (guest.h) and the node grows to 0x38
 * with a host link at +0x30, the host layout every unit of the node list uses
 * (texture_cache_register_list, texture_cache_release_archive, texture_cache_release_list, texture_cache_reset_and_free_list, texture_cache_free_loaded_list, texture_cache_release_all_but_capture).
 * The heap index text_heap is a 4-byte int.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; plan section 5.3.
 *
 * The archive's table sits at archive + offset_10: a count, then 0x2C-byte entries
 * (name, texture name record, size). An index past the count returns 0. An entry
 * whose name is already in the loaded-resource list loaded_texture_list bumps the node's,
 * record's and slot's reference counts and returns the entry size. Otherwise the
 * entry's image follows the table's zero padding, after the earlier entries' images;
 * a "GCIX" header is skipped (to a "GVRT" at +0x10, else by 0xC), the image is
 * registered (texture_cache_register_gvr) under the next serial texture_serial, and a new node holding
 * a copy of the entry is pushed on the list. Returns the entry size, or 0 when the
 * registration fails. The registration overwrites the entry's size word (the record's
 * third word), which is restored afterwards.
 */

/* 0x2C-byte table entry: name, registration record, stored size. */

/* Loaded-resource node: a copy of the entry plus a reference count and link. */

/* The tracked arena's hidden header before each payload (arena_allocate_node). */

/* The archive's block size, from the tracked arena header every model loader's block
 * has (file_load_whole, aram_cache_read_back); 0 when the header does not describe this block. */
static u32 archive_length(TextureArchive *archive)
{
    ArenaHeader *arena = (ArenaHeader *)((u8 *)archive - sizeof(ArenaHeader));

    return arena->value_00 == GUEST(archive) ? arena->size_04 : 0;
}

static inline LoadedTexture *find_entry(ArchiveEntry *entries, s32 index)
{
    LoadedTexture *node;
    s8 *name;

    node = loaded_texture_list;
    if (node == 0) {
        return 0;
    }
    name = entries[index].name_00;
    while (node != 0) {
        if (string_compare_no_case(node, name) == 0) {
            return node;
        }
        node = node->next_30;
    }
    return 0;
}

/* The picture a node of the list has. 0: none. */
static const TextureImage *picture_of(LoadedTexture *node)
{
    TextureRecord *record = HOST(node->entry_20.record_08);

    return record == 0 || record->slot_0C == 0 ? 0 : &((TextureSlot *)HOST(record->slot_0C))->image_04;
}

/* The largest loaded picture of a name, or of that name as name_apart signs it (its first letter below '0'). 0: none. */
static LoadedTexture *largest_of_name(const s8 *name)
{
    LoadedTexture *largest = 0, *node;

    if (name[0] == 0) {
        return 0;
    }
    for (node = loaded_texture_list; node != 0; node = node->next_30) {
        const s8 *other = (const s8 *)node;

        if (picture_of(node) == 0 || string_compare_no_case((s8 *)other + 1, (s8 *)name + 1) != 0 ||
            ((u8)other[0] >= '0' && ((u8)other[0] | 0x20) != ((u8)name[0] | 0x20))) {
            continue;
        }
        if (largest == 0 || picture_of(node)->width_0C * picture_of(node)->height_10 >
                                picture_of(largest)->width_0C * picture_of(largest)->height_10) {
            largest = node;
        }
    }
    return largest;
}

/*
 * name_apart (port; from texture_cache_register_archive_texture, while the land beyond the world map's loaded cells is
 *   there: src/features/worldmap/far_land.c).
 * Game: none. The cache knows a picture by its name alone, and some names of the map's cell files stand for pictures of
 *   different sizes in different cells, so of 25 cells the first one's was drawn in all: the ground by the ship was
 *   blurred by a far cell's smaller picture (Mac, 2026-12-26, 028ea334 with its file names mended). All 26 such names
 *   differ in size (Mac, the first version of every cell file). Cell 44's own ground is the small one of its name (64x64,
 *   128x128 in 15 others); the game shows it the larger, loaded before by a neighbour.
 * In: a file just loaded, its table in host byte order and its pictures not yet.
 * Out: none.
 * Side effects: a picture whose name is held by a smaller one gets another name, in the file's table and in its
 *   models' lists: the first letter becomes a sign for its size, so that the same picture of two files stays one. One
 *   with a larger one there takes that one's name.
 * Confirmed: not yet run in the game.
 */
static void name_apart(TextureArchive *archive)
{
    u8 *start = (u8 *)archive;
    s32 *table = (s32 *)(start + archive->offset_10);
    s32 count = table[0];
    ArchiveEntry *entries = (ArchiveEntry *)(table + 1);
    u32 length = archive_length(archive);
    u8 *data = (u8 *)&entries[count];
    s32 i;

    if (count <= 0 || length == 0) {
        return;
    }
    while (data < start + length && *data == 0) {
        data++;
    }
    for (i = 0; i < count; data += entries[i].size_28, i++) {
        LoadedTexture *held = largest_of_name(entries[i].name_00);
        u8 *tag = data;
        char name[0x20];
        u32 letters, at, wide, high, sign;

        if (held == 0 || data + 0x20 > start + length) {
            continue;
        }
        while (tag < data + 0x10 && fn_8025EF48((char *)tag, texture_file_inner_magic, 4) != 0) {
            tag += 4;
        }
        wide = (u32)tag[0xC] << 8 | tag[0xD]; /* still as on the disc */
        high = (u32)tag[0xE] << 8 | tag[0xF];
        if (wide == 0 || high == 0) {
            continue;
        }
        if (picture_of(held)->width_0C * picture_of(held)->height_10 >= wide * high) {
            /* The same, or the larger one's there to be shared, as the game's nine cells do: under its name. */
            sign = *(const u8 *)held;
            if ((sign | 0x20) == ((u8)entries[i].name_00[0] | 0x20u)) {
                continue;
            }
        } else {
            for (sign = 1; wide > 8; wide >>= 1) {
                sign += 5;
            }
            for (; high > 8 && sign < 0x2F; high >>= 1) {
                sign++;
            }
        }
        for (letters = 0; letters < sizeof(name) && entries[i].name_00[letters] != 0; letters++) {
            name[letters] = (char)entries[i].name_00[letters];
        }
        if (letters < 2 || letters == sizeof(name)) {
            continue;
        }
        for (at = 0; at + letters < (u32)((u8 *)&entries[count] - start); at++) {
            u32 same = 0;

            while (same < letters && (start[at + same] | 0x20) == ((u8)name[same] | 0x20)) {
                same++;
            }
            if (same == letters && start[at + letters] == 0 &&
                (at == 0 || start[at - 1] < '0' || start[at - 1] > 'z')) {
                start[at] = (u8)sign;
                at += letters;
            }
        }
    }
}

s32 texture_cache_register_archive_texture(s32 index, TextureArchive *archive)
{
    s8 *data;
    s32 size;
    s32 *header;
    ArchiveEntry *entries;
    ArchiveEntry *entry;
    LoadedTexture *node;
    TextureRecord *owner;
    s32 count;
    s8 *name;
    s32 offset;
    s32 i;

    /* Every model loader starts at entry 0 on a freshly loaded file. */
    if (index == 0) {
        skies_texture_archive_to_host(archive, archive_length(archive));
        skies_language_word_pictures(archive); /* skies: language: the pictures with words (docs/language.md) */
        if (skies_far_land_running()) {
            name_apart(archive);
        }
    }

    header = (s32 *)((u8 *)archive + archive->offset_10);
    count = *header++;
    if (count <= index) {
        return 0;
    }
    entries = (ArchiveEntry *)header;
    node = find_entry((ArchiveEntry *)header, index);
    if (node != 0) {
        node->references_2C++;
        owner = HOST(node->entry_20.record_08);
        owner->references_10++;
        ((TextureSlot *)HOST(owner->slot_0C))->references_44++;
        return entries[index].size_28;
    }

    /* The entry data follows the table after zero padding, packed in entry order. */
    name = (s8 *)header + count * 0x2C;
    while (*name == 0) {
        name++;
    }
    offset = 0;
    for (i = 0; i < index; i++) {
        offset += entries[i].size_28;
    }
    data = name + offset;
    size = entries[i].size_28;
    if (fn_8025EF48(data, ((const s8 *)&texture_file_magic), 4) == 0) {
        if (fn_8025EF48(data + 0x10, ((const s8 *)&texture_file_inner_magic), 4) == 0) {
            data += 0x10;
        } else {
            data += 0xC;
        }
    }
    entry = &entries[i];
    if (texture_cache_register_gvr(entry->registration_20, texture_serial, data) == -1) {
        /* The port's addition (docs/modding/files.md): retail's callers take the 0 for the
         * archive's end, so the textures after this one are never cached and the first
         * draw that names one reads a missing image. A mod's file whose textures outgrow
         * the retail-sized texture memory does that; say so before it crashes. */
        skies_log(3, "skies::textures", "texture %.32s (%d of %d in its file) did not fit in the texture memory; "
                  "the file's textures after it are not loaded", (const char *)entry->name_00, (int)index + 1,
                  (int)count);
        return 0;
    }
    texture_serial++;
    node = heap_allocate_zeroed(text_heap, sizeof(LoadedTexture));
    node->next_30 = loaded_texture_list;
    loaded_texture_list = node;
    words_copy_block(node, entry, 0x2C);
    string_to_lower(loaded_texture_list);
    loaded_texture_count++;
    node->references_2C++;
    entries[i].size_28 = size;
    return size;
}

/* --- 0x80227D5C: register one GVR texture image with the texture cache --- */

/*
 * Departure from the decomp: the image's headers are put into host byte order first, at the one
 * point every registered image passes (texture_data.h); the texture name record and
 * the stack list keep their retail layout, so their pointer words hold guest
 * addresses (guest.h). The texture descriptor the name record points at must have a
 * guest address, so it is a 0x44-byte heap block (text_heap) for the duration of
 * the call instead of a stack buffer; retail's record is left pointing at a dead
 * stack buffer, the host's at a freed block, and nothing reads it afterwards. The
 * descriptor and image addresses reach render_texture_fill_descriptor and render_texture_fill_name as pointers
 * instead of s32s.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; plan section 5.3.
 *
 * Fills a texture descriptor from the image's texture header (texels at +0x10, format
 * word at +0x8, u16 width and height at +0xC/+0xE) and points the name record at it
 * with the in-memory image flags 0x40800000 and the id. The descriptor's texel
 * pointer is then moved back to the image's start: a "GVRT" tag 0, 0x10 or 0x20
 * bytes before the texels marks the texture header, and the image starts 0x10 bytes
 * before that (its "GCIX" chunk). The record is loaded as a one-entry list
 * (texture_list_load_all); on failure the id's cache entry is released (render_texture_release_by_key) and the
 * record's resource word cleared. Returns the load's result.
 */

/* The retail search for the "GVRT" tag at or before the texels `base`: how far back
 * from `base` the descriptor's pointer moves, or -1 when no tag is found. */
static inline s32 image_offset(s8 *base)
{
    s8 *candidate;
    u32 offset;

    offset = 0;
    do {
        candidate = base - offset;
        if (candidate[0] == 'G' && candidate[1] == 'V' &&
            candidate[2] == 'R' && candidate[3] == 'T') {
            return (s32)(offset + 0x10);
        }
        offset += 0x10;
    } while (offset <= 0x20);
    return -1;
}

s32 texture_cache_register_gvr(TextureName *name_record, s32 owner,
                ImageChunk *file_data) {
    TextureList registration;
    ImageDescriptor *descriptor;
    ImageDescriptor *list;
    s8 *base;
    s32 back;
    s32 result;

    /* The tags are bytes, so the image's start is known before anything numeric is
     * read: convert its headers here. */
    back = image_offset((s8 *)file_data->field_10);
    if (back >= 0) {
        skies_texture_image_to_host((s8 *)file_data->field_10 - back);
    }

    descriptor = heap_allocate_zeroed(text_heap, sizeof(ImageDescriptor));
    if (descriptor == 0) {
        debug_print_compiled_out("texture_cache_register_gvr: no heap for a texture descriptor");
        return -1;
    }
    render_texture_fill_descriptor(descriptor, file_data->field_10,
                file_data->field_08, file_data->field_0c, file_data->field_0e);
    render_texture_fill_name(name_record, descriptor, owner, 0x40800000);
    list = HOST(name_record->name_00);
    base = HOST(list->field_00);
    if (back >= 0) {
        list->field_00 = GUEST(base - back);
    }

    registration.names_00 = GUEST(name_record);
    registration.count_04 = 1;
    result = texture_list_load_all(&registration);
    if (result == -1) {
        render_texture_release_by_key((u32)owner);
        name_record->record_08 = 0;
    }
    heap_free(text_heap, descriptor);
    return result;
}

/* --- 0x80227E74: the next texture serial id --- */

/* Returns the next serial id from texture_serial (post-increment). */
s32 texture_cache_next_serial(void) {
    return texture_serial++;
}

/* --- 0x80227E84: find the texture cache record of a texture id --- */

/*
 * Departure from the decomp: the cache's 0x18-byte records keep their retail layout (the table is allocated
 * and indexed at 0x18 bytes), so a record's slot word holds a guest address (guest.h).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Returns null for id 0xFFFEFFFF. Otherwise searches the 0x400 records for one whose
 * slot holds `id`, records its index in texture_cache_found_index and returns it; null when none.
 */

void *texture_cache_find_record(u32 id) {
    s32 i;
    TextureRecord *record;

    if (id + 0x10000U == 0xFFFFU) {
        return 0;
    }

    record = texture_cache_records;
    for (i = 0; i < 0x400; record++, i++) {
        if (record->slot_0C != 0 && ((TextureSlot *)HOST(record->slot_0C))->key_00 == id) {
            texture_cache_found_index = i;
            return record;
        }
    }

    return 0;
}

/* --- 0x80228014: reset the texture cache and free the loaded-texture list --- */

void texture_cache_reset_and_free_list(void) {
    LoadedTexture *node;

    render_texture_release_all_slots();
    if ((node = loaded_texture_list) != 0) {
        while (node != 0) {
            LoadedTexture *next = node->next_30;
            heap_free(text_heap, node);
            node = next;
        }
        loaded_texture_list = 0;
    }

    loaded_texture_count = 0;
    texture_serial = 0x10000;
}

/* --- 0x8022807C: free the loaded-texture list --- */

void texture_cache_free_loaded_list(void) {
    LoadedTexture *node;

    if ((node = loaded_texture_list) != 0) {
        while (node != 0) {
            LoadedTexture *next = node->next_30;
            heap_free(text_heap, node);
            node = next;
        }

        loaded_texture_count = 0;
        loaded_texture_list = 0;
    }
}

/* --- 0x802280D4: release every cached texture but the capture texture and empty the loaded-resource list --- */

/*
 * Departure from the decomp: the cache's 0x18-byte records
 * keep their retail layout (the table is allocated and indexed at 0x18 bytes), so a
 * record's slot word holds a guest address (guest.h); the node list's links are host
 * pointers (0x38-byte nodes, link at +0x30, texture_cache_register_archive_texture), which retail carries
 * through the u32 it also uses as the key bound, so the walk keeps the link in a
 * pointer of its own.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * For each of the 0x400 cache records with a slot: a key below 0xFFFFFFF0 other than
 * the capture texture 0x1869E has its image freed (render_texture_free_slot_image) and the record and
 * slot cleared (texture_cache_clear_record); the others are kept, and the live count render_texture_live_count
 * becomes one past the last kept record. Every node of loaded_texture_list is freed, the
 * serial texture_serial restarts at 0x10000 and the node count loaded_texture_count at 0.
 */

void texture_cache_release_all_but_capture(void) {
    u32 scratchWord = -0x10;
    LoadedTexture *next;
    s32 index = 0;
    TextureRecord *state = texture_cache_records;
    s32 last = -1;
    LoadedTexture *node;

    do {
        TextureSlot *child = HOST(state->slot_0C);

        if (child != 0) {
            u32 value = child->key_00;

            if (value < scratchWord && value != 0x1869E) {
                if (render_texture_free_slot_image(state) == 1) {
                    texture_cache_clear_record(state);
                }
            } else {
                last = index;
            }
        }

        index++;
        state++;
    } while (index < 0x400);

    render_texture_live_count = last + 1;
    if ((node = loaded_texture_list) != 0) {
        while (node != 0) {
            next = node->next_30;
            heap_free(text_heap, node);
            node = next;
        }
        loaded_texture_list = 0;
    }

    texture_serial = 0x10000;
    loaded_texture_count = 0;
}

/* --- 0x802281BC: reset the texture cache --- */

void texture_cache_reset(int unused) {
    (void)unused;
    render_texture_release_all_slots();
}

/* --- 0x802281DC: clear a texture cache record and its slot --- */

/*
 * Departure from the decomp: the cache's 0x18-byte records keep their retail layout (the table is
 * allocated and indexed at 0x18 bytes), so a record's slot word holds a guest address
 * (guest.h).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Empties the record's slot, when it has one (key -1, texture header and references
 * zeroed), and the record (mode -1, no slot, counts zeroed).
 */

void texture_cache_clear_record(TextureRecord *state) {
    TextureSlot *child = HOST(state->slot_0C);

    if (child != 0) {
        child->key_00 = -1;
        child->image_04.format_00 = 0;
        child->image_04.field_04 = 0;
        child->image_04.palette_format_08 = 0;
        child->image_04.width_0C = 0;
        child->image_04.height_10 = 0;
        child->image_04.size_14 = 0;
        child->image_04.flags_18 = 0;
        child->image_04.data_1C = 0;
        child->references_44 = 0;
    }

    state->palette_08 = -1;
    state->size_code_00 = 0;
    state->control_04 = 0;
    state->slot_0C = 0;
    state->field_14 = 0;
    state->references_10 = 0;
}
