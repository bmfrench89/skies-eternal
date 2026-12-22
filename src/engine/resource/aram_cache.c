/*
 * aram_cache: sixteen often-loaded files kept in audio RAM.
 *
 * aram_cache_fill_step fills the cache, a state per call: it loads each of the files named
 * in aram_cache_file_paths and transfers it to ARAM, recording where in the directory
 * aram_cache_directory (0x20-byte entries, under a checksum). aram_cache_find_path finds a path among
 * the names, aram_cache_has_resource says whether its entry is present and aram_cache_read_back reads it
 * back. The directory is saved and restored across a soft reset (aram_cache_save_directory,
 * aram_cache_restore_directory).
 */

#include "loader.h"

typedef unsigned int skies_size_t;

typedef signed int s32;
typedef signed char s8;
typedef unsigned char u8;
typedef unsigned int u32;

typedef __typeof__(sizeof(0)) size_t;

typedef struct CacheEntry {
    u32 valid;       /* 0x00 */
    u32 owner;       /* 0x04: ARQ owner, 2 */
    u32 reserved;    /* 0x08 */
    u32 priority;    /* 0x0C: ARQ priority, 1 */
    u32 buffer;      /* 0x10: retail's main-memory buffer; 0 on the host */
    u32 destination; /* 0x14: ARAM address */
    u32 length;      /* 0x18 */
    u32 callback;    /* 0x1C: retail's aram_cache_transfer_callback; 0 on the host */
} CacheEntry;

typedef char cache_entry_size[sizeof(CacheEntry) == 0x20 ? 1 : -1];

typedef struct CacheEntryRead {
    s32 valid;       /* 0x00 */
    u32 owner;       /* 0x04 */
    u32 reserved;    /* 0x08 */
    u32 priority;    /* 0x0C */
    u32 buffer;      /* 0x10 */
    u32 destination; /* 0x14: ARAM address */
    u32 length;      /* 0x18 */
    u32 callback;    /* 0x1C */
} CacheEntryRead;

typedef struct AramCacheHasResourceEntry {
    s32 valid_00;
    u8 pad_04[0x1C];
} AramCacheHasResourceEntry;

extern char *aram_cache_file_paths[];
extern u8 aram_cache_directory[];
extern u32 aram_cache_checksum;
extern volatile s32 aram_transfer_done;
extern s32 aram_cache_fill_index;
extern u32 aram_cache_cursor;
extern CacheEntry *aram_cache_fill_entry;
extern SkiesLoader *aram_cache_fill_loader;

extern void disc_change_to_root(void);
extern s32 stepped_loader_state(SkiesLoader *loader);
extern void stepped_loader_set_result(SkiesLoader *loader, void **slot);
extern void stepped_loader_release_forward(SkiesLoader *loader);
extern SkiesLoader *stepped_loader_open_forward(const char *path);
extern void disc_error_show_until_recovered(void);
extern s32 disc_error_message_for_status(void);
extern void arena_free_list0_clone(void *buffer);
extern void *arena_allocate_tracked(u32 size);
extern u32 fn_802421B8(void);
extern char *fn_8025ED74(char *str, const char *substr);
extern void* memcpy(void* dest, const void* src, skies_size_t n);
extern void *memset(void *dest, s32 value, skies_size_t size);
extern void skies_aram_read(void *destination, u32 aram, u32 length);
extern void skies_aram_write(u32 aram, const void *source, u32 length);

void aram_cache_restore_directory(void);
void aram_cache_save_directory(void);
s32 aram_cache_fill_step(s32 *state);
s32 aram_cache_find_path(const char *path);
void *aram_cache_read_back(s32 index);
s32 aram_cache_has_resource(s32 index);
void aram_cache_transfer_callback(void);

/* --- 0x8022A7F4: restore the resource-cache directory after a soft reset --- */

/* Soft-reset path of game_boot: restore the 0x204-byte resource-cache
 * directory from the fixed main-RAM scratch at 0x80800000 after
 * boot_clear_static_data_band has cleared the static band. */
void aram_cache_restore_directory(void) {
    memcpy(aram_cache_directory, (const void*)0x80800000, 0x204);
}

/* --- 0x8022A824: save the resource-cache directory across a soft reset --- */

/* Soft-reset path of game_boot: save the resource-cache directory to
 * the fixed main-RAM scratch at 0x80800000 before the static clear. */
void aram_cache_save_directory(void) {
    memcpy((void*)0x80800000, aram_cache_directory, 0x204);
}

/* --- 0x8022A854: fill the resource cache in ARAM, one state per call --- */

/*
 * Departure from the decomp: the loader record is the host layout in loader.h, the cache
 * directory keeps its retail 0x20-byte entries, and each transfer completes at
 * once.
 * Port rule: preserve retail ABI and data assumptions; "Recovered 2026-09-27
 * (batch 11)" (aram_cache_transfer_callback).
 *
 * The directory aram_cache_directory is 0x204 bytes the game checksums (aram_cache_checksum) and
 * saves across a soft reset, and aram_cache_read_back and aram_cache_has_resource index it in 0x20-byte
 * entries. Retail's entry holds the main-memory buffer as a pointer, which would
 * widen the entry on a 64-bit host. Only this function writes that field, and it
 * frees the buffer straight after, so the host stores 0 there (and in the callback
 * field) and keeps every other field at its retail offset.
 *
 * The cursor aram_cache_cursor is an ARAM address (retail declares it a pointer, and
 * only this function uses it), and the loader's result slot is a host pointer
 * rather than retail's int.
 *
 * Retail queues each upload with ARQ and spins on aram_transfer_done until the
 * completion callback aram_cache_transfer_callback raises it, from interrupt context. The host
 * copies into ARAM at once (skies_aram_write) and then runs the callback, which
 * porting rules allows ("an atomic flag or a synchronous completion").
 */

/* The loader's result for the current file. Retail keeps it in lbl_80347868, an
 * int that only this function uses. */
static void *cache_result;

static u32 cache_checksum(void)
{
    const u8 *pointer = aram_cache_directory;
    u32 sum = 0;
    s32 i;

    for (i = 0; i != 0x204; i++) {
        sum += *pointer++;
    }
    return sum;
}

s32 aram_cache_fill_step(s32 *state)
{
    s32 result = 0;
    s32 valid;
    void *buffer;

    switch (*state) {
    case 0:
        valid = aram_cache_checksum == cache_checksum();
        if (!valid) {
            memset(aram_cache_directory, 0, 0x204);
            aram_cache_checksum = cache_checksum();
            *state = 1;
            aram_cache_fill_index = 0;
            aram_cache_cursor = fn_802421B8() + 0x800000;
            disc_change_to_root();
        } else {
            *state = 5;
        }
        break;
    case 1:
        aram_cache_fill_entry = (CacheEntry *)(aram_cache_directory + aram_cache_fill_index * 0x20);
        aram_cache_fill_loader = stepped_loader_open_forward(aram_cache_file_paths[aram_cache_fill_index]);
        cache_result = 0;
        stepped_loader_set_result(aram_cache_fill_loader, &cache_result);
        *state = 2;
        break;
    case 2:
        if (stepped_loader_state(aram_cache_fill_loader) == 2) {
            *state = 3;
        } else if (disc_error_message_for_status() != -1) {
            disc_error_show_until_recovered();
        }
        break;
    case 3:
        buffer = aram_cache_fill_loader->buffer;
        aram_cache_fill_entry->length = aram_cache_fill_loader->aligned;
        aram_cache_fill_entry->buffer = 0;
        aram_cache_fill_entry->destination = aram_cache_cursor;
        aram_cache_cursor = (aram_cache_cursor + aram_cache_fill_entry->length + 0x1F) & ~0x1Fu;
        aram_cache_fill_entry->owner = 2;
        aram_cache_fill_entry->priority = 1;
        aram_cache_fill_entry->callback = 0;
        aram_cache_fill_entry->reserved = 0;
        aram_transfer_done = 0;
        skies_aram_write(aram_cache_fill_entry->destination, buffer, aram_cache_fill_entry->length);
        aram_cache_transfer_callback();
        aram_cache_fill_entry->valid = 1;
        arena_free_list0_clone(buffer);
        stepped_loader_release_forward(aram_cache_fill_loader);
        aram_cache_fill_index++;
        if (aram_cache_fill_index >= 0x10) {
            *state = 4;
        } else {
            *state = 1;
        }
        break;
    case 4:
        aram_cache_checksum = cache_checksum();
        *state = 5;
        break;
    case 5:
        result = 1;
        break;
    }
    return result;
}

/* --- 0x8022ABEC: find a path among the sixteen cached names --- */

s32 aram_cache_find_path(const char *path) {
    char lower[0x40];
    char *dst;
    u32 index;
    s32 ch;

    if ((dst = lower) != 0 && path != 0) {
        for (;;) {
            ch = *path;
            if ((s8)ch == 0) {
                break;
            }
            if ((s8)ch >= 'A' && (s8)ch <= 'Z') {
                *dst = ch + ('a' - 'A');
            } else {
                *dst = ch;
            }
            path++;
            dst++;
        }
        *dst = 0;
    }

    index = 0;
    while (index < 16) {
        if (fn_8025ED74(aram_cache_file_paths[index], lower) != 0) {
            return index;
        }
        index++;
    }

    return -1;
}

/* --- 0x8022ACA8: read a cached resource back from ARAM --- */

/*
 * Departure from the decomp: the transfer completes at once, and the destination is a host pointer.
 * Port rule: preserve retail ABI and data assumptions; "Recovered 2026-09-27
 * (batch 11)" (aram_cache_transfer_callback).
 *
 * When the cache directory's checksum holds and entry `index` is valid, allocates
 * the entry's length, copies it out of ARAM and returns the buffer; otherwise (or
 * when the allocation fails) returns null. Retail queues the copy with ARQ, passing
 * the buffer as a u32 and the entry's stored callback, and spins on aram_transfer_done
 * until that callback raises it. The host copies with skies_aram_read and leaves
 * aram_transfer_done as retail's callback would, set.
 *
 * The directory entries are aram_cache_fill_step's (src/engine/resource/fn_8022A854.c).
 */

static s32 cache_valid(void)
{
    u32 sum = 0;
    s32 i;

    for (i = 0; i != 0x204; i++) {
        sum += aram_cache_directory[i];
    }
    return aram_cache_checksum == sum;
}

void *aram_cache_read_back(s32 index)
{
    CacheEntryRead *entry;
    void *buffer;

    if (!cache_valid()) {
        return 0;
    }
    entry = &((CacheEntryRead *)aram_cache_directory)[index];
    if (entry->valid == 0) {
        return 0;
    }
    buffer = arena_allocate_tracked(entry->length);
    if (buffer != 0) {
        aram_transfer_done = 0;
        skies_aram_read(buffer, entry->destination, entry->length);
        aram_transfer_done = 1;
    }
    return buffer;
}

/* --- 0x8022AE04: whether a cached resource is present --- */

static inline s32 aram_cache_has_resource_checksum_ok(void)
{
    u32 sum;
    s32 valid;
    s32 i;

    valid = 0;
    sum = valid;
    for (i = 0; i != 0x204; i++) {
        sum += aram_cache_directory[i];
    }
    if (aram_cache_checksum == sum) {
        valid = 1;
    }
    return valid;
}

s32 aram_cache_has_resource(s32 index)
{
    s32 present = 0;

    if (aram_cache_has_resource_checksum_ok()) {
        present = ((AramCacheHasResourceEntry *)aram_cache_directory)[index].valid_00;
    }
    return present;
}

/* --- 0x8022AE88: the completion callback of the cache transfers --- */

/* Completion callback of aram_cache_fill_step's cache transfers: raises the flag
 * that aram_cache_fill_step busy-waits on. */
void aram_cache_transfer_callback(void) {
    aram_transfer_done = 1;
}
