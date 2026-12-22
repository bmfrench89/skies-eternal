/*
 * loader: file loaders (loader.h), stepped a frame at a time or run to the end.
 *
 * A loader is a record of one open disc file and its read. loader_open_stepped opens one to
 * be stepped (loader_step_aklz steps it, decoding AKLZ data as it arrives; loader_step_all
 * steps every active one each frame; loader_start_stepped starts one and reports its state),
 * loader_cancel cancels it and loader_release releases it. loader_open_sync opens a file and
 * loader_load_sync loads it into the record's buffer without returning, pumping the
 * frame-level loaders while it waits.
 */

#include "loader.h"

typedef signed int s32;

typedef struct EntryStateSnapshot {
    s32 initial;
} EntryStateSnapshot;

/* skies: a disc path, or this battle's own version of it (src/features/restorations/smoking_pose.c) */
extern const char *skies_smoking_pose_path(const char *path);
extern char loader_state_message[];
extern char loader_step_message[];
extern char loader_load_message[];
extern int loader_drive_status;
extern s32 lbl_803471D0;
extern char disc_root_path;

extern int DVDGetDriveStatus(void);
extern void aklz_decode_slice(SkiesLoader *loader);
extern void aklz_decode_file_sync(SkiesLoader *loader);
extern s32 disc_error_show_until_recovered(void);
extern s32 disc_error_message_for_status(void);
extern void boot_report_fatal_error(const char *file, s32 line, const char *message, ...);
extern void system_poll_reset_and_disc(s32 reset);
extern void arena_free_list0_clone(void *value);
extern void *arena_allocate_tracked(s32 size);
extern s32 fn_8023A4B0(const char *path);
extern s32 fn_8023A7A4(s32 handle, void *out);
extern int fn_8023A8E0(void *arg0);
extern void fn_8023AB28(const char *path);
extern void fn_8023AB88(void *file, void *address, u32 length, u32 offset, void (*callback)(void), s32 priority);
extern s32 fn_8023CD10(void *file);
extern void fn_8023CE18(void *file, s32 mode);

int loader_cached_drive_status(void);
void loader_cache_drive_status(void);
void loader_step_all(s32 unused0);
void loader_clear_pending_flag(void);
void disc_change_to_root(void);
s32 loader_cancel(SkiesLoader *loader);
void loader_release(SkiesLoader *loader);
SkiesLoader *loader_open_stepped(const char *path);
SkiesLoader *loader_open_sync(char *path);
s32 loader_step_aklz(SkiesLoader *loader);
s32 loader_start_stepped(SkiesLoader *entry);
s32 loader_load_sync(SkiesLoader *loader);

/* --- 0x801C621C: the cached DVD drive status --- */

/* Returns the cached DVD drive status (refreshed by loader_cache_drive_status). */
int loader_cached_drive_status(void) {
    return loader_drive_status;
}

/* --- 0x801C6224: cache the DVD drive status --- */

/* Caches DVDGetDriveStatus() in loader_drive_status. */
void loader_cache_drive_status(void) {
    loader_drive_status = DVDGetDriveStatus();
}

/* --- 0x801C6248: step every active loader --- */

/*
 * Departure from the decomp: the record is
 * the host layout in loader.h, with its list link a pointer.
 * Port rule: preserve retail ABI and data assumptions.
 */

/*
 * Steps every active file loader (loader_step_aklz) and unlinks those that reach
 * state 4 (done) from the list loader_list; the argument is unused.
 */
void loader_step_all(s32 unused0) {
    SkiesLoader *entry;
    SkiesLoader *scan;
    SkiesLoader *next;

    entry = loader_list;
    while (entry != 0) {
        loader_step_aklz(entry);
        if (entry->state == 4) {
            scan = loader_list;
            if (scan != 0) {
                if (scan == entry) {
                    loader_list = scan->next;
                } else {
                    do {
                        next = scan->next;
                        if (next == entry) {
                            scan->next = entry->next;
                            break;
                        }
                        scan = next;
                    } while (next != 0);
                }
            }
        }
        entry = entry->next;
    }
}

/* --- 0x801C62D8: clear lbl_803471D0 --- */

/* Clears lbl_803471D0 (no read of it exists in the retail binary). */
void loader_clear_pending_flag(void) {
    lbl_803471D0 = 0;
}

/* --- 0x801C62E4: change to the root directory of the disc --- */

#pragma optimize_for_size on
/* Changes the DVD current directory to "/" (fn_8023AB28 = DVDChangeDir). */
void disc_change_to_root(void) {
    fn_8023AB28(&disc_root_path);
}
#pragma optimize_for_size reset

/* --- 0x801C6308: cancel a loader --- */

/*
 * Departure from the decomp: the record is the host
 * layout in loader.h, with its list link a pointer.
 * Port rule: preserve retail ABI and data assumptions.
 */

/*
 * Cancels a file loader (mode 1 makes loader_step_aklz cancel the transfer and
 * finish) and unlinks it from the active list; returns 1.
 */
s32 loader_cancel(SkiesLoader *loader) {
    SkiesLoader *current;
    SkiesLoader *next;

    loader->mode = 1;
    loader_step_aklz(loader);

    current = loader_list;
    if (current != 0) {
        if (current == loader) {
            loader_list = current->next;
        } else {
            do {
                next = current->next;
                if (next == loader) {
                    current->next = loader->next;
                    break;
                }
                current = next;
            } while (next != 0);
        }
    }

    return 1;
}

/* --- 0x801C6384: release a loader --- */

/*
 * Departure from the decomp: the record is the host
 * layout in loader.h.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Closes the loader's DVD file, frees its chunk and window buffers, then the loader.
 */

/*
 * Closes a loader's DVD file, frees its chunk (+0x70) and header/window
 * (+0x78) buffers and then the loader itself.
 */
void loader_release(SkiesLoader *loader) {
    fn_8023A8E0(loader->file);

    if (loader->chunk != 0) {
        arena_free_list0_clone(loader->chunk);
        loader->chunk = 0;
    }

    if (loader->window != 0) {
        arena_free_list0_clone(loader->window);
        loader->window = 0;
    }

    arena_free_list0_clone(loader);
}

/* --- 0x801C63EC: open a stepped file loader --- */

/*
 * Departure from the decomp: the record
 * is the host layout in loader.h. Retail allocates 0xA0 bytes and clears the
 * buffer, result slot and list link as s32 words.
 * Port rule: preserve retail ABI and data assumptions; "Retail bugs the port
 * must handle" (loader_open_stepped).
 *
 * Opens `path` into a new loader in state 2, step 1, with a 0x1000-byte header and
 * window buffer; returns null if the path or the open fails. Unlike retail, a
 * failed open frees the loader instead of leaking it.
 */

__declspec(section ".sdata2") extern const char loader_source_name[];

SkiesLoader *loader_open_stepped(const char *path)
{
    SkiesLoader *loader;
    s32 handle;

    loader = arena_allocate_tracked(SKIES_LOADER_SIZE);
    if (loader == 0) {
        boot_report_fatal_error(loader_source_name, 0x425, 0);
        return 0;
    }
    handle = fn_8023A4B0(skies_smoking_pose_path(path)); /* skies: --dreamcast-victory-pose */
    if (handle == -1 || fn_8023A7A4(handle, loader->file) != 1) {
        arena_free_list0_clone(loader);
        return 0;
    }
    loader->total = SKIES_LOADER_FILE_LENGTH(loader);
    loader->chunk = 0;
    loader->window = arena_allocate_tracked(0x1000);
    if (loader->window == 0) {
        boot_report_fatal_error(loader_source_name, 0x447, 0);
    }
    loader->aligned = 0;
    loader->step = 1;
    loader->mode = 0;
    loader->next = 0;
    loader->state = 2;
    loader->buffer = 0;
    loader->result = 0;
    loader->owned = 0;
    loader->priority = 0;
    loader->base_priority = 0;
    return loader;
}

/* --- 0x801C64DC: synchronous file open --- */

/*
 * Departure from the decomp: the record is the host layout in loader.h, and the AKLZ header is read
 * big-endian. Retail allocates 0xA0 bytes and compares the header as native words.
 * Port rule: preserve retail ABI and data assumptions; "Retail bugs the port
 * must handle" (loader_open_sync).
 *
 * Opens `path`, reads its 0x20-byte header while pumping the frame-level loaders,
 * and sets the record up for loader_load_sync: a plain file reads whole; an AKLZ file
 * gets a compressed chunk buffer (up to 0x20000 bytes) and a 0x1000-byte window.
 * Unlike retail, a failed open frees the loader instead of leaking it.
 */

__declspec(section ".sdata2") extern const char loader_source_name[];

/*
 * loader_open_sync: opens a disc file for a synchronous load (plain or AKLZ-compressed).
 *
 * Game: the loader behind every synchronous file load: opens the file, reads its 0x20-byte
 *   header and prepares the record that loader_load_sync then steps.
 * In: path, the disc path.
 * Out: the loader record (loader.h), or null when the open fails.
 * Side effects: allocates the record; for an AKLZ file a compressed chunk buffer (up to
 *   0x20000 bytes) and a 0x1000-byte window, with the compressed stream starting at +0x10;
 *   pumps the frame-level loaders while the header reads.
 * Confirmed: read from code; its first read offset (+0x10) is where the --check-converters
 *   AKLZ decoder has to start (from +0x20, /ending/sr.mll decodes to zeros)
 *   (the development notes "Check a converter change over the whole disc").
 */
SkiesLoader *loader_open_sync(char *path)
{
    SkiesLoader *loader;
    u8 header[0x20] __attribute__((aligned(32)));
    s32 entry;
    s32 size;

    loader = arena_allocate_tracked(SKIES_LOADER_SIZE);
    if (loader == 0) {
        boot_report_fatal_error(loader_source_name, 0x399, 0);
        return 0;
    }
    entry = fn_8023A4B0(skies_smoking_pose_path(path)); /* skies: --dreamcast-victory-pose */
    if (entry == -1 || fn_8023A7A4(entry, loader->file) != 1) {
        arena_free_list0_clone(loader);
        return 0;
    }
    loader->total = SKIES_LOADER_FILE_LENGTH(loader);
    fn_8023AB88(loader->file, header, 0x20, 0, 0, 2);
    while (fn_8023CD10(loader->file) != 0) {
        if (disc_error_message_for_status() != -1) {
            disc_error_show_until_recovered();
        }
        system_poll_reset_and_disc(0);
    }
    loader->compressed = skies_aklz_header(header, &size);
    if (loader->compressed == 0) {
        loader->aligned = (SKIES_LOADER_FILE_LENGTH(loader) + 0x1F) & ~0x1F;
        loader->step = 3;
        loader->offset = 0;
        loader->chunk = 0;
        loader->window = 0;
    } else {
        loader->aligned = (size + 0x1F) & ~0x1F;
        loader->offset = 0x10;
        loader->step = 5;
        loader->chunk = arena_allocate_tracked(loader->total < 0x20000 ? loader->total : 0x20000);
        if (loader->chunk == 0) {
            boot_report_fatal_error(loader_source_name, 0x3EE, 0);
        }
        loader->window = arena_allocate_tracked(0x1000);
        if (loader->window == 0) {
            boot_report_fatal_error(loader_source_name, 0x3F9, 0);
        }
    }
    loader->mode = 0;
    loader->next = 0;
    loader->state = 1;
    loader->owned = 0;
    loader->buffer = 0;
    loader->result = 0;
    loader->priority = 0;
    loader->base_priority = 0;
    return loader;
}

/* --- 0x801C6714: step a file loader (AKLZ) --- */

/*
 * Departure from the decomp: the record is the host layout in loader.h, and the AKLZ header
 * is read big-endian. Retail compares the header as native words.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * States 4 (done) and 0 (failed) return at once; state 1 or a missing result slot
 * fails. Mode 1 cancels the read and finishes. Otherwise the loader is busy (3)
 * and runs its step: read the 0x20-byte header, then either read the whole file
 * (plain) or read 0x20000-byte chunks and decode each with aklz_decode_slice (AKLZ). The
 * output goes to `*result` when it is set, else to a buffer the loader allocates,
 * and is stored in `*result` once the load is done.
 */

__declspec(section ".sdata2") extern const char loader_source_name[];

static inline void clear_window(SkiesLoader *loader)
{
    s32 i;

    for (i = 0; i < 0xFEE; i++) {
        loader->window[i] = 0;
    }
}

/*
 * loader_step_aklz: steps a file loader, decompressing AKLZ files as they arrive.
 *
 * Game: loads the game's disc files (models, scripts, textures) in the background; AKLZ is the
 *   game's compressed file format.
 * In: loader, the loader record (loader.h): state, mode, result slot.
 * Out: the loader's state (4 done, 0 failed, 3 busy).
 * Side effects: reads the 0x20-byte header, then the whole file or 0x20000-byte chunks decoded
 *   by aklz_decode_slice; allocates the output buffer when the caller gave none, stores it in
 *   *result.
 * Confirmed: chosen as one of the byte-order swap points of disc data (the development notes
 *   5.3); the AKLZ header is read big-endian here. Every route loads through it (inferred).
 */
s32 loader_step_aklz(SkiesLoader *loader)
{
    s32 status;
    s32 ready;
    s32 valid;
    s32 size;
    s32 chunk;
    u32 aligned;

    if (loader->state == 4 || loader->state == 0) {
        return loader->state;
    }
    if (loader->state == 1) {
        loader->state = 0;
        boot_report_fatal_error(loader_source_name, 0x2D0, loader_state_message);
        return loader->state;
    }
    if (loader->result == 0) {
        loader->state = 0;
        boot_report_fatal_error(loader_source_name, 0x2D8, loader_step_message);
        return loader->state;
    }
    if (loader->mode == 1) {
        loader->step = 8;
        loader->aligned = -1;
    } else {
        loader->state = 3;
    }
    switch (loader->step) {
    case 1:
        fn_8023AB88(loader->file, loader->window, 0x20, 0, 0, 2);
        loader->step = 2;
    case 2:
        status = fn_8023CD10(loader->file);
        loader_drive_status = status;
        switch (status) {
        case 0:
            ready = 1;
            break;
        case 4:
        case 5:
        default:
            ready = 0;
            break;
        }
        if (ready == 1) {
            valid = skies_aklz_header(loader->window, &size);
            loader->compressed = valid;
            if (valid == 0) {
                loader->aligned = (SKIES_LOADER_FILE_LENGTH(loader) + 0x1F) & ~0x1F;
                loader->step = 3;
                loader->offset = 0;
                loader->chunk = 0;
                arena_free_list0_clone(loader->window);
                loader->window = 0;
            } else {
                loader->aligned = (size + 0x1F) & ~0x1F;
                loader->offset = 0x10;
                loader->step = 5;
                if (loader->total < 0x20000) {
                    loader->chunk = arena_allocate_tracked(loader->total);
                } else {
                    loader->chunk = arena_allocate_tracked(0x20000);
                }
                if (loader->chunk == 0) {
                    boot_report_fatal_error(loader_source_name, 0x31A, 0);
                }
            }
            if (*loader->result == 0) {
                loader->buffer = arena_allocate_tracked(loader->aligned);
                loader->owned = 1;
            } else {
                loader->buffer = *loader->result;
                loader->owned = 0;
            }
        }
        break;
    case 3:
        fn_8023AB88(loader->file, loader->buffer, loader->aligned, 0, 0, 2);
        loader->step = 4;
    case 4:
        status = fn_8023CD10(loader->file);
        loader_drive_status = status;
        switch (status) {
        case 0:
            loader->state = 4;
            loader->step = 0;
            break;
        case 4:
        case 5:
        default:
            break;
        }
        break;
    case 5:
        loader->position = 0x10;
        loader->count = 0;
        loader->index = 0;
        loader->fill = 0xFEE;
        clear_window(loader);
        loader->flags = 0;
        loader->step = 6;
        loader->decoder_step = 1;
    case 6:
        if (loader->offset >= loader->total) {
            loader->step = 0;
        } else {
            if (loader->offset + 0x20000 >= loader->total) {
                chunk = loader->total - loader->offset;
            } else {
                chunk = 0x20000;
            }
            aligned = (chunk + 0x1F) & ~0x1F;
            fn_8023AB88(loader->file, loader->chunk, aligned, loader->offset, 0, 2);
            loader->offset += aligned;
            loader->step = 7;
        }
    case 7:
        status = fn_8023CD10(loader->file);
        loader_drive_status = status;
        switch (status) {
        case 0:
            loader->step = 9;
            ready = 1;
            break;
        case 4:
        case 5:
        default:
            ready = 0;
            break;
        }
        if (ready) {
        case 9:
            aklz_decode_slice(loader);
        }
        break;
    case 8:
        fn_8023CE18(loader->file, 0);
        loader->state = 4;
        loader->step = 0;
        break;
    }
    if (loader->state == 4) {
        *loader->result = loader->buffer;
    }
    return loader->state;
}

/* --- 0x801C6BC8: start a stepped loader and report its state --- */

/*
 * Departure from the decomp: the record is the host layout in loader.h, with its list link a pointer.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * A loader in state 2 becomes busy (3) and joins the end of the active list
 * loader_list, which loader_step_all steps every frame.
 */

__declspec(section ".sdata2") extern const char loader_source_name[];

s32 loader_start_stepped(SkiesLoader *entry) {
    SkiesLoader *current;
    EntryStateSnapshot state;

    state.initial = entry->state;
    if (state.initial == 4 || state.initial == 0) {
        return state.initial;
    }

    if (entry->state == 1) {
        entry->state = 0;
        boot_report_fatal_error(loader_source_name, 0x285, loader_state_message);
    }

    if (entry->state == 2) {
        entry->state = 3;
        if ((current = loader_list) == 0) {
            loader_list = entry;
        } else {
            while (current->next != 0) {
                if (current == entry) {
                    goto done;
                }
                current = current->next;
            }
            current->next = entry;
        }
    }

done:
    return entry->state;
}

/* --- 0x801C6C7C: synchronous load into the record's buffer, pumping the frame-level loaders while it waits --- */

/*
 * Departure from the decomp: the record is the host
 * layout in loader.h.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * A plain file is read whole; an AKLZ file is decoded by aklz_decode_file_sync. Returns the
 * load length.
 */

__declspec(section ".sdata2") extern const char loader_source_name[];

s32 loader_load_sync(SkiesLoader *loader)
{
    s32 i;

    if (loader->state == 2) {
        loader->state = 0;
        boot_report_fatal_error(loader_source_name, 0x1DB, loader_load_message);
        return loader->state;
    }
    if (loader->compressed == 0) {
        fn_8023AB88(loader->file, loader->buffer, loader->aligned, 0, 0, 2);
        while (fn_8023CD10(loader->file) != 0) {
            system_poll_reset_and_disc(0);
            if (disc_error_message_for_status() != -1) {
                disc_error_show_until_recovered();
            }
        }
        loader->state = 4;
        return loader->aligned;
    }
    loader->position = 0x10;
    loader->index = loader->count = i = 0;
    loader->fill = 0xFEE;
    for (; i < 0xFEE; i++) {
        loader->window[i] = 0;
    }
    loader->flags = 0;
    loader->step = 6;
    loader->decoder_step = 1;
    aklz_decode_file_sync(loader);
    loader->state = 4;
    return loader->aligned;
}
