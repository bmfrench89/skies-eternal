/*
 * file_request: the queue of file reads the game makes without waiting.
 *
 * file_request_queue_read queues a read of a file (file_request_queue_read_with_callback with a completion callback) and
 * returns its request; file_request_pump_queue pumps the queue, stepping one request at a time
 * (file_request_step) through the loaders (loader.c). file_request_is_complete says whether a request
 * has completed, file_request_take_result takes its result and file_request_cancel_owner cancels and releases
 * it. file_load_whole loads a whole file and returns it. The short functions after it
 * are the names the rest of the game calls the loaders and the disc by.
 */

#include "request_queue.h"
#include "loader.h"

typedef unsigned int skies_size_t;

struct LoaderStartSteppedEntry;
struct LoaderOpenSteppedOwner;

typedef struct FileLoadIntoBufferWaitingOwner {
    char pad_00[0x48];
    void *field_48;
} FileLoadIntoBufferWaitingOwner;

typedef struct LoaderReleaseOwner LoaderReleaseOwner;

extern const char file_request_queue_read_message1[];
extern const char file_request_queue_read_message2[];
extern const char file_request_null_message[];
extern const char file_request_source_name[];
extern char disc_saved_directory;

extern s32 loader_cancel(SkiesLoader *entry);
extern void loader_release(SkiesLoader *entry);
extern SkiesLoader *loader_open_stepped(const char *path);
extern SkiesLoader *loader_open_sync(const char *path);
extern s32 loader_start_stepped(SkiesLoader *entry);
extern s32 loader_load_sync(SkiesLoader *loader);
extern void boot_report_fatal_error(const char *file, int line, const char *message, ...);
extern void debug_print_compiled_out(const char *format, ...);
extern void string_to_lower(char *str);
extern void arena_free_list2(void *block);
extern void arena_free_list0_clone(void *value);
extern void *arena_allocate_list2(u32 size);
extern void *arena_allocate_tracked(int size);
extern void skies_log(int level, const char *module, const char *format, ...);
extern int fn_8023A4B0(const char *path);
extern int fn_8023AB28(const char *path);
extern char *fn_8025ED74(char *str, const char *substr);
extern char *fn_8025F0DC(char *dst, const char *src, unsigned int n);
extern char *fn_8025F120(char *dst, const char *src);
extern __SIZE_TYPE__ strlen(const char *str);

s32 file_request_step(Request *request);
s32 file_request_pump_queue(void);
void *file_request_take_result(void *handle);
void file_request_cancel_owner(void *handle);
int file_request_is_complete(void *handle);
void *file_request_queue_read(const char *path);
void *file_request_queue_read_with_callback(const char *path, RequestCallback callback, void *context);
void file_request_pump_once(void);
void *file_load_whole(const char *path);
void file_path_join_or_split(char *path, char *parent, char *basename);
int disc_change_directory(const char *path);
int disc_change_to_saved_directory(void);
int stepped_loader_state(struct LoaderStartSteppedEntry *entry);
void stepped_loader_set_result(SkiesLoader *loader, void **slot);
int file_load_into_buffer_waiting(FileLoadIntoBufferWaitingOwner *owner, void *buffer, int size);
int file_exists_on_disc(const char *path);
void stepped_loader_release_forward(LoaderReleaseOwner *loader);
struct LoaderOpenSteppedOwner *stepped_loader_open_forward(const char *path);
void *file_open_forward(const char *path);

/* --- 0x801CBD48: step one file request --- */

/*
 * Departure from the decomp: the request has
 * the queue's host layout and the open file is the loader's host record (loader.h),
 * so the request's output slot goes into the loader's result field and the request
 * priority (retail +0x88) is SkiesLoader.priority.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/request_queue.h).
 *
 * A cancelled request finishes. State 0 points the loader's output at the request
 * and moves to 2; state 2 steps the read (loader_start_stepped) and fails the request on an
 * error; state 4 is done. Returns 2 when finished, else 1.
 */

s32 file_request_step(Request *request) {
    s32 finished = 0;
    SkiesLoader *entry;
    s32 status;

    if (request->cancelled_20 == 1) {
        request->state_14 = 4;
    }
    entry = request->entry_04;
    if (entry != 0) {
        entry->priority = 5;
    }
    switch (request->state_14) {
    case 0:
        entry->result = &request->buffer_08;
        request->state_14 = 2;
        break;
    case 2:
        status = loader_start_stepped(entry);
        if (status == 3) {
            status = 1;
        } else if (status == 4) {
            status = 2;
        } else {
            status = 0;
        }
        if (status == 2) {
            request->result_10 = -1;
            request->state_14 = 4;
        }
        break;
    case 4:
        finished = 1;
        break;
    }
    return finished ? 2 : 1;
}

/* --- 0x801CBE38: file request queue pump --- */

/*
 * Departure from the decomp: requests
 * and owners have the queue's host layout and the open file is the loader's host
 * record (loader.h): its output length (retail +0x54) is SkiesLoader.aligned and its
 * priorities (retail +0x88/+0x8C) SkiesLoader.priority and base_priority. The value
 * retail passed through a pointer-typed local is the length, kept as an s32.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/request_queue.h).
 *
 * Until the queue is empty: picks the request with the highest file priority, opens
 * its owner's file if needed, steps it (file_request_step); a request still reading
 * returns 4. A finished one runs its callback (unless cancelled or failed), hands
 * the data to its owner, closes the file, frees what it owns and leaves the queue.
 * Returns 3.
 *
 * Retail frees a finished request and then reads its next link from the freed
 * block, which works on the console because the block is still intact; the host
 * reads the link first (the heap's red zones poison a freed block).
 */

/*
 * file_request_pump_queue: pumps the file request queue.
 *
 * Game: services the game's queued file loads each frame: picks the highest-priority
 *   request, opens and steps its file, and on completion runs its callback and hands the
 *   data to its owner.
 * In: none. Reads the request queue (request_queue.h) and the open file's loader record.
 * Out: 4 while a request is still reading, else 3 when the queue is empty.
 * Side effects: opens and closes files, runs callbacks, frees finished requests and what
 *   they own, unlinks them from the queue.
 * Confirmed: an ASan run (heap red zones) caught retail reading a finished request's next
 *   link after freeing it; the port reads the link first (the development notes "Retail
 *   reads freed or unterminated memory").
 */
s32 file_request_pump_queue(void) {
    Request **link;
    Request *node;
    Request **cursor;
    Request *request;
    SkiesLoader *entry;
    s32 status;
    s32 priority;
    s32 other;
    void *value;
    RequestResult result;

    while (file_request_queue != 0) {
        link = 0;
        if (file_request_queue != 0) {
            link = &file_request_queue;
            for (cursor = &file_request_queue->next_30; (node = *cursor) != 0; cursor = &node->next_30) {
                if ((*link)->entry_04 != 0) {
                    priority = (*link)->entry_04->priority;
                } else {
                    priority = 1;
                }
                if (node->entry_04 != 0) {
                    other = node->entry_04->priority;
                } else {
                    other = 1;
                }
                if (priority < other) {
                    link = cursor;
                }
            }
        }
        request = *link;
        if (request->owner_24 != 0 && request->entry_04 == 0 && request->result_10 != -1) {
            request->buffer_08 = 0;
            (*link)->entry_04 = loader_open_stepped((*link)->owner_24->path_00);
            if ((*link)->entry_04 == 0) {
                /* The port's addition: retail wrote through the null when the file was not
                 * there. Say which file and fail the read (result -1, finished), so the
                 * requester sees a failed read instead of the game crashing here. */
                skies_log(2, "skies::files", "%s: no such file on the disc or in the mods (a background read)",
                          (*link)->owner_24->path_00);
                (*link)->result_10 = -1;
                (*link)->state_14 = 4;
            } else {
                (*link)->entry_04->base_priority = 1;
                (*link)->entry_04->priority = 1;
            }
        }
        status = file_request_step(*link);
        if (status == 1) {
            request = *link;
            request->result_10 = (s32)request->entry_04->aligned;
            (*link)->size_1C = (s32)request->entry_04->aligned;
            value = (*link)->buffer_08;
            (*link)->owner_24->buffer_04 = value;
            (*link)->data_18 = value;
            return 4;
        }
        entry = (*link)->entry_04;
        if (entry != 0) {
            entry->priority = entry->base_priority;
        }
        request = *link;
        if (request->callback_28 != 0 && request->cancelled_20 == 0 && status != -1) {
            if (request->owner_24 != 0) {
                result.handle_00 = request->owner_24->path_00;
            } else {
                result.handle_00 = 0;
            }
            request = *link;
            result.buffer_04 = request->data_18;
            result.size_08 = request->size_1C;
            request->callback_28(request->context_2C, &result);
            value = result.buffer_04;
            (*link)->data_18 = value;
            (*link)->owner_24->buffer_04 = value;
            (*link)->size_1C = result.size_08;
        }
        if ((*link)->owner_24 != 0) {
            (*link)->owner_24->path_00 = 0;
            entry = (*link)->entry_04;
            if (entry != (SkiesLoader *)(*link)->owner_24 && entry != 0) {
                loader_release(entry);
                (*link)->entry_04 = 0;
            }
        }
        if ((*link)->owned_0C != 0) {
            arena_free_list2((*link)->buffer_08);
        }
        request = *link;
        *link = request->next_30; /* retail reads the link after freeing the request */
        arena_free_list2(request);
    }
    return 3;
}

/* --- 0x801CC0A0: take a file request's result --- */

/*
 * Departure from the decomp: the owner
 * comes as its handle (request_queue.h).
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/request_queue.h).
 *
 * While the request is pending (path word set) returns 0; otherwise frees the owner
 * and returns the data it received.
 */

void *file_request_take_result(void *handle)
{
    RequestOwner *owner = request_owner(handle);
    void *result;

    if (owner->path_00 != 0) {
        return 0;
    }

    result = owner->buffer_04;
    arena_free_list2(owner);
    return result;
}

/* --- 0x801CC0E4: cancel and release a file request owner --- */

/*
 * Departure from the decomp: requests and owners have the queue's host layout and the owner comes as its
 * handle (request_queue.h); retail's struct for them
 * has padding at retail offsets.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/request_queue.h).
 */

/*
 * Cancels and releases a file-request owner ("fpauto") created by
 * file_request_queue_read/file_request_queue_read_with_callback: marks its queued requests cancelled, pumps the
 * queue once, then frees its data buffer and the owner itself.
 */
void file_request_cancel_owner(void *handle) {
    RequestOwner *owner = request_owner(handle);
    Request *node;

    if (owner == 0) {
        boot_report_fatal_error(file_request_source_name, 0x2C7, file_request_null_message);
    }

    node = file_request_queue;
    if (node != 0) {
        if (node->owner_24 == owner && node->entry_04 != 0) {
            loader_cancel(node->entry_04);
        }

        node = file_request_queue;
        while (node != 0) {
            if (node->owner_24 == owner) {
                /* +0x10 result, +0x20 cancel flag. */
                node->result_10 = -1;
                node->cancelled_20 = 1;
            }
            node = node->next_30;
        }

        file_request_pump_queue();
    }

    if (owner->buffer_04 != 0) {
        arena_free_list0_clone(owner->buffer_04);
        owner->buffer_04 = 0;
    }

    arena_free_list2(owner);
}

/* --- 0x801CC1A4: has a file request completed? --- */

/*
 * Departure from the decomp: the owner
 * comes as its handle (request_queue.h), and its path word is a whole pointer that
 * file_request_pump_queue clears when it retires the request; retail tests it as a u32.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/request_queue.h).
 */

int file_request_is_complete(void *handle)
{
    return request_owner(handle)->path_00 == 0;
}

/* --- 0x801CC1B4: queue a file read --- */

/*
 * Departure from the decomp: the owner and the request get the
 * queue's one host layout and are allocated at host size; retail allocates 8 bytes
 * plus the path and 0x34 bytes, which the unit's own pointer struct overruns on a
 * 64-bit host. The owner goes back as its handle (request_queue.h).
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/request_queue.h).
 */

/*
 * file_request_queue_read: queues an automatic file read ("Fio Auto") and returns its handle.
 *
 * Game: background loads the field and menus request by path.
 * In: path.
 * Out: the owner as a handle: its guest address in the pointer-typed return (request_queue.h).
 * Side effects: allocates an owner holding a copy of the path (8 bytes plus the path) and a
 *   0x34-byte request node (host-sized here), appended to the queue file_request_queue. Allocation
 *   failures are only reported (debug_print_compiled_out), not handled.
 * Confirmed: read from code. The handle is already a guest address, so callers store and pass
 *   it unchanged, never through GUEST() (the development notes, "A 32-bit value that is
 *   already a guest address"). Override since the milestone 2 import (PR #44).
 */
void *file_request_queue_read(const char *path) {
    RequestOwner *owner;
    Request *node;
    Request *cursor;
    Request *next;

    /* 8-byte owner header, then the path and its terminator. */
    owner = arena_allocate_list2(sizeof(RequestOwner) + strlen(path) + 1);
    if (owner == 0) {
        debug_print_compiled_out(file_request_queue_read_message2, path);
    }

    owner->path_00 = (char *)(owner + 1);
    fn_8025F120(owner->path_00, path);
    owner->buffer_04 = 0;

    node = arena_allocate_list2(sizeof(Request));
    if (node == 0) {
        debug_print_compiled_out(file_request_queue_read_message1);
    }

    node->field_00 = 0;
    node->entry_04 = 0;
    node->buffer_08 = 0;
    node->data_18 = 0;
    node->owned_0C = 0;
    node->result_10 = 0;
    node->size_1C = 0;
    node->state_14 = 0;
    node->cancelled_20 = 0;
    node->owner_24 = owner;
    node->callback_28 = 0;
    node->context_2C = 0;
    node->next_30 = 0;

    /* Append at the tail: the head slot is treated as a node's next field. */
    cursor = (Request *)&file_request_queue;
    for (;;) {
        next = *(Request **)cursor;
        if (next == 0) {
            break;
        }
        cursor = (Request *)&next->next_30;
    }
    *(Request **)cursor = node;

    return request_handle(owner);
}

/* --- 0x801CC2A0: queue a file read with a completion callback --- */

/*
 * Departure from the decomp: the owner and the request get the
 * queue's one host layout and are allocated at host size; retail allocates 8 bytes
 * plus the path and 0x34 bytes, which the unit's own pointer struct overruns on a
 * 64-bit host. The owner goes back as its handle (request_queue.h).
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/request_queue.h).
 */

/*
 * Same as file_request_queue_read, but the request node also carries a completion
 * callback (+0x28) and its context (+0x2C), which file_request_pump_queue calls with
 * the loaded buffer.
 */
void *file_request_queue_read_with_callback(const char *path, RequestCallback callback, void *context) {
    RequestOwner *owner;
    Request *node;
    Request *cursor;
    Request *next;

    owner = arena_allocate_list2(sizeof(RequestOwner) + strlen(path) + 1);
    if (owner == 0) {
        debug_print_compiled_out(file_request_queue_read_message2, path);
    }

    owner->path_00 = (char *)(owner + 1);
    fn_8025F120(owner->path_00, path);
    owner->buffer_04 = 0;

    node = arena_allocate_list2(sizeof(Request));
    if (node == 0) {
        debug_print_compiled_out(file_request_queue_read_message1);
    }

    node->field_00 = 0;
    node->entry_04 = 0;
    node->buffer_08 = 0;
    node->data_18 = 0;
    node->owned_0C = 0;
    node->result_10 = 0;
    node->size_1C = 0;
    node->state_14 = 0;
    node->cancelled_20 = 0;
    node->owner_24 = owner;
    node->callback_28 = callback;
    node->context_2C = context;
    node->next_30 = 0;

    cursor = (Request *)&file_request_queue;
    for (;;) {
        next = *(Request **)cursor;
        if (next == 0) {
            break;
        }
        cursor = (Request *)&next->next_30;
    }
    *(Request **)cursor = node;

    return request_handle(owner);
}

/* --- 0x801CC3A4: pump the file request queue once --- */

/*
 * Pumps the file-request queue once (file_request_pump_queue).
 */
void file_request_pump_once(void) {
    file_request_pump_queue();
}

/* --- 0x801CC3C4: load a whole file --- */

/*
 * Departure from the decomp: the
 * record is the host layout in loader.h.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Opens `path` (loader_open_sync), allocates its load length, loads into it
 * (loader_load_sync), releases the loader and returns the buffer; null when the open or
 * the allocation fails. Unlike retail, a failed allocation releases the loader.
 */

/*
 * file_load_whole: loads a whole file synchronously and returns its buffer.
 *
 * Game: loads disc files the game needs at once (inferred from its callers' use).
 * In: path.
 * Out: the buffer, or null when the open or the allocation fails.
 * Side effects: opens a loader (loader_open_sync), allocates the load length, loads (loader_load_sync),
 *   releases the loader; unlike retail, also releases it when the allocation fails.
 * Confirmed: read from code; one of the byte-order swap points of disc data in
 *   the development notes 5.3. Override since the milestone 2 import (PR #44).
 */
void *file_load_whole(const char *path)
{
    SkiesLoader *loader;
    void *buffer;

    loader = loader_open_sync(path);
    if (loader == 0) {
        /* The port's addition: retail's callers do not check, so say which file before
         * the null is read (a mod's scene can name a model no file holds). */
        skies_log(2, "skies::files", "%s: no such file on the disc or in the mods", path);
        return 0;
    }
    buffer = arena_allocate_tracked(loader->aligned);
    if (buffer == 0) {
        skies_log(2, "skies::files", "%s: no room for its %u bytes in the arena",
                  path, (unsigned)loader->aligned);
        loader_release(loader);
        return 0;
    }
    loader->buffer = buffer;
    loader_load_sync(loader);
    loader_release(loader);
    return buffer;
}

/* --- 0x801CC434: join or split a path at its last slash --- */

__declspec(section ".sdata2") extern char file_path_separator[];

void file_path_join_or_split(char *path, char *parent, char *basename) {
    int slash_index;
    int replacing = 1;
    int parent_length;
    char *slash;

    if (path == 0 || (signed char)*path == '\0') {
        return;
    }

    do {
        slash = fn_8025ED74(path, file_path_separator);
        if (slash == 0) {
            replacing = 0;
        } else {
            *slash = '/';
        }
    } while (replacing != 0);

    if (basename != 0) {
        char *scan;

        slash_index = ((skies_size_t (*)(const char *))strlen)(path) - 1;
        scan = path + slash_index;
        for (; slash_index >= 0; slash_index--, scan--) {
            if (*scan == '/') {
                break;
            }
        }

        if (slash_index < 0) {
            fn_8025F120(basename, path);
        } else {
            fn_8025F120(basename, &path[slash_index + 1]);
            string_to_lower(basename);
        }
    }

    if (parent != 0) {
        *parent = '\0';
        if (slash_index >= 0) {
            fn_8025F0DC(parent, path, slash_index + 1);
            parent[slash_index + 1] = '\0';
        }

        string_to_lower(parent);
        parent_length = ((skies_size_t (*)(const char *))strlen)(parent);
        if (parent_length > 1) {
            char *last = &parent[parent_length - 1];
            if (*last == '/') {
                *last = '\0';
            }
        }
    }
}

/* --- 0x801CC578: change the disc directory --- */

int disc_change_directory(const char *path) {
    return fn_8023AB28(path);
}

/* --- 0x801CC598: change to the directory disc_saved_directory --- */

int disc_change_to_saved_directory(void) {
    return fn_8023AB28(&disc_saved_directory);
}

/* --- 0x801CC5BC: a stepped loader's state as running, done or failed --- */

int stepped_loader_state(struct LoaderStartSteppedEntry *entry) {
    int state = loader_start_stepped(entry);
    int result;

    if (state == 3) {
        result = 1;
    } else if (state == 4) {
        result = 2;
    } else {
        result = 0;
    }
    return result;
}

/* --- 0x801CC600: set a loader's result slot --- */

/*
 * Departure from the decomp: the slot is a
 * pointer in the host record (loader.h). Retail stores it as an int at +0x4C.
 * Port rule: preserve retail ABI and data assumptions; "Retail bugs the port
 * must handle" (flags_hook_return_one / stepped_loader_set_result).
 *
 * Callers pass a third argument that retail ignores; so does the host.
 */

void stepped_loader_set_result(SkiesLoader *loader, void **slot)
{
    loader->result = slot;
}

/* --- 0x801CC608: load a file into a buffer, waiting --- */

int file_load_into_buffer_waiting(FileLoadIntoBufferWaitingOwner *owner, void *buffer, int size) {
    owner->field_48 = buffer;
    return loader_load_sync(owner);
}

/* --- 0x801CC62C: whether a file is on the disc --- */

int file_exists_on_disc(const char *path) {
    return fn_8023A4B0(path) != -1;
}

/* --- 0x801CC65C: release a loader (forwarder) --- */

void stepped_loader_release_forward(LoaderReleaseOwner *loader) {
    loader_release(loader);
}

/* --- 0x801CC67C: open a stepped loader (forwarder) --- */

struct LoaderOpenSteppedOwner *stepped_loader_open_forward(const char *path) {
    return loader_open_stepped(path);
}

/* --- 0x801CC69C: open a file (forwarder) --- */

void *file_open_forward(const char *path) {
    return loader_open_sync(path);
}
