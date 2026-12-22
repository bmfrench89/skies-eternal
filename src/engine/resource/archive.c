/*
 * archive: the packed archive (.mll), a directory of 0x20-byte records and the
 * members' data after it.
 *
 * archive_load_whole loads one whole; archive_total_size gives its total size, archive_member_size a
 * member's size and archive_member_data the address of a member's data.
 */

#include "archive_data.h"

typedef signed short s16;

typedef signed int s32;
typedef unsigned int u32;
struct ResourceState;
struct FileRequestQueueReadOwner;

typedef struct ArchiveEntry {
    char name[0x14];
    s32 offset;
    s32 size;
    s32 pad_1C;
} ArchiveEntry;

typedef struct Archive {
    s32 pad_00;
    s16 count;
    s16 pad_06;
    ArchiveEntry entries[1];
} Archive;

typedef struct {
    char pad[0x1c];
    s32 offset;
} OffsetEntry;

_Static_assert(__builtin_offsetof(Archive, entries) == 8, "directory records start at +0x08");
_Static_assert(sizeof(ArchiveEntry) == 0x20, "directory records are 0x20 bytes");
_Static_assert(sizeof(OffsetEntry) == 0x20, "directory records are 0x20 bytes from +0x08");

extern int file_request_is_complete(struct ResourceState *state);
extern struct FileRequestQueueReadOwner *file_request_queue_read(const char *path);
extern void *file_load_whole(const char *path);

s32 archive_total_size(Archive *archive);
s32 archive_member_size(s32 *archive, s32 index);
void *archive_member_data(void *archive, s32 index);
int archive_read_completed(struct ResourceState *state);
struct FileRequestQueueReadOwner *archive_queue_read(const char *path);
void *archive_load_whole(const char *path);

/* --- 0x801E48A8: total byte size of a .mll archive --- */

/*
 * Departure from the decomp: a
 * directory record's address is computed on the archive pointer, where the decomp cast
 * the record array's address through a u32, truncating it.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Returns the header and directory size (8 + 0x20 per record) plus every record's data
 * size (+0x18).
 */

/* One 0x20-byte directory record of a packed archive. */

/* Archive header: entry count at +4, directory records from +8. */

static inline s32 archive_entry_size(Archive *archive, s32 index)
{
    ArchiveEntry *entry =
        (ArchiveEntry *)((char *)archive->entries + index * sizeof(ArchiveEntry));

    return entry->size;
}

/*
 * archive_total_size: the total byte size of a packed .mll archive.
 *
 * Game: used when a screen loads one of the disc's .mll archives, copies an entry out and
 *   shrinks the archive (arena_allocate_or_move_list0) past it: the discovery archive /field/HrsBin_Hakken.mll
 *   (discovery_archive_load) and the menu's archive (field_menu_load_archive), among others.
 * In: archive (entry count s16 at +4; 0x20-byte directory records from +8: name[0x14], offset
 *   +0x14, size +0x18).
 * Out: 8 + 0x20 per record + the sum of the records' sizes.
 * Side effects: none.
 * Confirmed: read from code. Its record layout (name[0x14]) is the authority for the .mll
 *   directory converter: names of 16 to 19 characters run into the word a `name[0x10]; u32`
 *   reading would have swapped (PR #46; the development notes "A zero word in the files you
 *   looked at can be the tail of a string").
 */
s32 archive_total_size(Archive *archive)
{
    s32 total = 0;
    s32 i;

    for (i = 0; i < archive->count; i++) {
        total += archive_entry_size(archive, i);
    }
    total += archive->count * 0x20 + 8;
    return total;
}

/* --- 0x801E4974: the size of an archive member --- */

/*
 * Returns the data size of archive directory record index (0x20-byte records
 * from +0x08, size at record +0x18).
 */
s32 archive_member_size(s32 *archive, s32 index) {
    return archive[index * 8 + 8];
}

/* --- 0x801E4984: the address of an archive member's data --- */

/*
 * Departure from the decomp: the archive is passed and offset as a pointer, where the decomp took it as an s32 and
 * cast the sum back, truncating the host address.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Returns the archive's address plus the data offset of directory record `index`
 * (0x20-byte records from +0x08, the offset at record +0x14).
 */

/*
 * Returns a pointer to the data of archive directory record index
 * (archive + record offset at +0x14).
 */
void *archive_member_data(void *archive, s32 index) {
    OffsetEntry *entry = (OffsetEntry *)archive;
    s32 offset = entry[index].offset;
    return (char *)archive + offset;
}

/* --- 0x801E4998: whether an archive's read has completed (forwarder) --- */

int archive_read_completed(struct ResourceState *state) {
    return file_request_is_complete(state);
}

/* --- 0x801E49B8: queue the read of an archive (forwarder) --- */

struct FileRequestQueueReadOwner *archive_queue_read(const char *path) {
    return file_request_queue_read(path);
}

/* --- 0x801E49D8: load a packed archive whole --- */

/*
 * Departure from the decomp: the archive's
 * header and directory are put into host byte order right after the load
 * (archive_data.h; plan section 5.3, "Byte order of disc data"), bounded by its block's
 * size. The archive module's readers archive_total_size, archive_member_size and archive_member_data read the
 * count, offsets and sizes natively; the members stay for their consumers to convert.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Loads `path` through file_load_whole and returns the block. Its callers load the .mll
 * archives: discovery_archive_load (HrsBin_Hakken), route_archive_load (ln_test), worldmap_screen_task
 * (hrs_wmap), ship_gauge_group_load_resources (HrsBin_sbp), mural_screen_load_archive and wanted_list_load_archive (wanted),
 * menu_resource_root_load (save_hrs, shop_hrse) and ending_task_step (/ending/sr, srok); each reads the
 * archive at once, so a failed load stops the game with the path (retail would read
 * the directory at address 0).
 */

void *archive_load_whole(const char *path) {
    void *archive = file_load_whole(path);

    skies_archive_to_host(archive, skies_archive_block_length(archive), path);
    return archive;
}
