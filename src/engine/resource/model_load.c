/*
 * model_load: loading a model file whole and registering its textures.
 *
 * model_load_relocate_mld relocates a loaded model file in place. model_load_register_textures, model_load_from_aram_cache
 * and model_load_with_textures take a file from memory, the ARAM cache or the disc and
 * register its textures; model_load_start_background starts the same load as a background task
 * (model_load_background_task, up to sixteen in the table model_load_tasks), model_load_background_status reads its
 * status, model_load_take_background takes the loaded file and model_load_cancel_background cancels it.
 *
 * The port's addition (--cigar and --dreamcast-dancer, docs/restorations.md): the four places
 * that shrink a loaded file to its texture table leave skies_model_room() bytes more, and
 * skies_model_loaded then puts the cigars and the trousers Legends cut there. Without the
 * options, or in a file with none of them, the room is 0.
 */

#include "guest.h"
#include "model_data.h"

/* skies: --cigar, --dreamcast-dancer (src/features/restorations/restored_models.h) */
extern unsigned int skies_model_room(const void *file);
extern void skies_model_loaded(void *header, unsigned int length, unsigned int room);

typedef unsigned char u8;

typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;
typedef unsigned short u16;

typedef struct OffsetList {
    s32 count;
    GuestPtr items[1];
} OffsetList;

typedef struct Chunk {
    u8 header_00[8];
    u8 body_08[1];
} Chunk;

typedef struct RelocatableTable {
    GuestPtr entries;
    s32 count;
} RelocatableTable;

typedef struct Record {
    u8 pad_00[8];
    GuestPtr pointer_08;
    GuestPtr pointer_0C;
    GuestPtr pointer_10;
    GuestPtr chunks_14;
    GuestPtr chunks_18;
    GuestPtr chunks_1C;
    GuestPtr table_20;
    u8 pad_24[0x44];
} Record;

typedef struct Header {
    s32 count;
    GuestPtr records;
} Header;

typedef struct ModelLoadRelocateMldArena {
    GuestPtr value_00;
    u32 size_04;
    u8 pad_08[0x18];
} ModelLoadRelocateMldArena;

typedef struct ModelLoadRegisterTexturesResource {
    u8 data_00[0x10];
    u32 tableOffset_10;
} ModelLoadRegisterTexturesResource;

typedef struct ModelLoadBackgroundTaskState {
    GuestPtr operation_00;
    GuestPtr name_04;
    GuestPtr resource_08;
    s32 scanIndex_0C;
    s32 cancel_10;
    s32 status_14;
    s32 completion_18;
    u16 value_1C;
} ModelLoadBackgroundTaskState;

typedef struct ModelLoadBackgroundTaskTask {
    u8 data_00[0x18];
    u8 flags_18;
    u8 state_19;
    u8 data_1A[0xA];
    ModelLoadBackgroundTaskState *work_24;
} ModelLoadBackgroundTaskTask;

typedef struct ModelLoadTakeBackgroundState {
    u8 data_00[0x8];
    GuestPtr result_08;
    u8 data_0C[0x8];
    s32 status_14;
} ModelLoadTakeBackgroundState;

typedef struct ModelLoadTakeBackgroundTask {
    u8 data_00[0x24];
    ModelLoadTakeBackgroundState *state_24;
} ModelLoadTakeBackgroundTask;

typedef struct ModelLoadBackgroundStatusState {
    u8 data_00[0x14];
    s32 status_14;
} ModelLoadBackgroundStatusState;

typedef struct ModelLoadBackgroundStatusTask {
    u8 data_00[0x24];
    ModelLoadBackgroundStatusState *state_24;
} ModelLoadBackgroundStatusTask;

typedef struct ModelLoadCancelBackgroundState {
    u8 data_00[0x10];
    s32 cancel_10;
} ModelLoadCancelBackgroundState;

typedef struct ModelLoadCancelBackgroundTask {
    u8 data_00[0x24];
    ModelLoadCancelBackgroundState *state_24;
} ModelLoadCancelBackgroundTask;

typedef struct ModelLoadStartBackgroundState {
    GuestPtr operation_00;
    GuestPtr name_04;
    GuestPtr resource_08;
    s32 scanIndex_0C;
    s32 cancel_10;
    s32 status_14;
    s32 completion_18;
    u8 data_1C[0x4];
} ModelLoadStartBackgroundState;

typedef struct ModelLoadStartBackgroundTask {
    u8 data_00[0x24];
    ModelLoadStartBackgroundState *state_24;
} ModelLoadStartBackgroundTask;

_Static_assert(sizeof(Record) == 0x68, "model records are 0x68 bytes");
_Static_assert(sizeof(Header) == 8, "the model file's record word is at +0x4");
_Static_assert(sizeof(ModelLoadRelocateMldArena) == 0x20, "arena node header is 0x20 bytes");
_Static_assert(sizeof(ModelLoadBackgroundTaskState) == 0x20, "the load's work record is 0x20 bytes, its name right after");
_Static_assert(sizeof(ModelLoadTakeBackgroundState) == 0x18, "the work record's status is at +0x14");
_Static_assert(sizeof(ModelLoadStartBackgroundState) == 0x20, "the load's work record is 0x20 bytes, its name right after");

extern char model_load_background_message[];
extern char model_load_start_background_message1[];
extern char model_load_start_background_message2[];
extern void *model_load_tasks[16];
extern s32 model_loads_pending;

extern void field_data_publish_memory(void *resource, char *name, u16 value);
extern void model_chunk_apply_pof0(Chunk *chunk);
extern ModelLoadRegisterTexturesResource *file_request_take_result(void *operation);
extern void file_request_cancel_owner(void *operation);
extern s32 file_request_is_complete(void *operation);
extern void *file_request_queue_read(char *name);
extern ModelLoadRegisterTexturesResource *file_load_whole(void *value);
extern s16 model_file_resolve_chunk(void *chunk);
extern void model_file_relocate_texture_list(RelocatableTable *table, u8 *base);
extern void debug_print_compiled_out(char *message, ...);
extern void *arena_resize_any_list(void *value, u32 size);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_counted_flagged_list0(u32 alignment, u32 size);
extern void task_release(void *object);
extern ModelLoadStartBackgroundTask *task_create_after_parent( void *owner, void (*callback)(ModelLoadStartBackgroundTask *));
extern void texture_cache_release_archive(void *resource, s32 value);
extern s32 texture_cache_register_archive_texture(s32 index, void *resource);
extern ModelLoadRegisterTexturesResource *aram_cache_read_back(s32 resourceIndex);
extern s32 aram_cache_has_resource(s32 resourceIndex);
extern void fn_80250850(void);
extern char *fn_8025F120(char *destination, const char *source);
extern u32 strlen(const char *text);

void model_load_relocate_mld(Header *header);
void *model_load_register_textures(ModelLoadRegisterTexturesResource *resource);
void *model_load_from_aram_cache(s32 resourceIndex);
void *model_load_with_textures(void *value);
void model_load_background_task(ModelLoadBackgroundTaskTask *task);
void *model_load_take_background(ModelLoadTakeBackgroundTask *task);
s32 model_load_background_status(ModelLoadBackgroundStatusTask *task);
s32 model_load_background_flag(void);
void model_load_cancel_background(ModelLoadCancelBackgroundTask *task);
ModelLoadStartBackgroundTask *model_load_start_background(void *owner, char *name);
void model_load_end_background_tasks(void);
void model_load_reset_task_table(void);

/* --- 0x801DAEB8: relocate a loaded model file (.mld) --- */

/*
 * Departure from the decomp: the file is put into host byte order first, once (model_data.h; plan section 5.3),
 * and keeps its retail layout, so every relocated offset becomes a guest address
 * (guest.h) instead of `offset + (u32)header`: the header's records word, each
 * record's +0x08/+0x0C/+0x10 words, its three chunk lists and their items, and its
 * texture list word. The base reaches the helpers as the file's host address
 * (model_file_relocate_texture_list takes it so). A file already relocated is left alone (retail would add
 * the base twice). The block size for the conversion's bounds comes from the tracked
 * arena header, as texture_cache_register_archive_texture reads it.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; plan section 5.3.
 *
 * A null record offset returns at once. For each 0x68-byte record: the three plain
 * offsets are relocated; the +0x14 list's items are relocated, passed to model_file_resolve_chunk
 * and advanced past their tag word when the chunk kind is known; the +0x18 list's
 * items are relocated and passed to model_file_resolve_chunk; the +0x1C list's items are relocated,
 * their chunks' POF0 streams applied (model_chunk_apply_pof0) and the items replaced by the
 * chunk bodies at +8; the +0x20 texture list goes to model_file_relocate_texture_list with the same base.
 */

/* Count-prefixed list of file offsets, patched in place to guest addresses. */

/* The tracked arena's hidden header before each payload (arena_allocate_node). */

/* The file's block size, from the tracked arena header every model loader's block
 * has; 0 when the header does not describe this block. */
static u32 model_length(Header *header)
{
    ModelLoadRelocateMldArena *arena = (ModelLoadRelocateMldArena *)((u8 *)header - sizeof(ModelLoadRelocateMldArena));

    return arena->value_00 == GUEST(header) ? arena->size_04 : 0;
}

static inline void relocate_items(OffsetList *list, u8 *base)
{
    s32 j;

    for (j = 0; j < list->count; j++) {
        if (list->items[j] != 0) {
            list->items[j] = GUEST(base + list->items[j]);
        }
    }
}

/* Registers each chunk and skips its tag word when it is a known kind. */
static inline void advance_chunks(OffsetList *list)
{
    GuestPtr *item;
    s32 count;
    s32 k;

    count = list->count;
    item = list->items;
    for (k = 0; k < count; item++, k++) {
        if (*item != 0) {
            if (model_file_resolve_chunk(HOST(*item)) >= 0) {
                *item = GUEST((u8 *)HOST(*item) + 4);
            }
        }
    }
}

static inline void visit_chunks(OffsetList *list)
{
    s32 count;
    s32 k;
    GuestPtr *item;

    count = list->count;
    item = list->items;
    for (k = 0; k < count; item++, k++) {
        if (*item != 0) {
            model_file_resolve_chunk(HOST(*item));
        }
    }
}

/* Binds each chunk and replaces the entry with its body. */
static inline void bind_chunks(OffsetList *list)
{
    Chunk *chunk;
    s32 count;
    s32 k;
    GuestPtr *item;

    count = list->count;
    item = list->items;
    for (k = 0; k < count; item++, k++) {
        chunk = (Chunk *)HOST(*item);
        if (chunk != 0) {
            model_chunk_apply_pof0(chunk);
            if (chunk == 0) {
                *item = GUEST(chunk);
            } else {
                *item = GUEST(chunk->body_08);
            }
        }
    }
}

/*
 * model_load_relocate_mld: relocates a loaded model file (.mld) in place.
 *
 * Game: every model file the game loads passes through it after the loader (model_file_load_and_relocate),
 *   from the title screen's "/title/title0.mld" to the field menu's sprites
 *   (menu_sprite_model_load -> model_load_with_textures); its output is what the model, texture and chunk readers walk.
 * In: header, the loaded file (record count +0x00, record array offset +0x04; 0x68-byte
 *   records with offsets at +0x08/+0x0C/+0x10, count-prefixed chunk lists at +0x14/+0x18/+0x1C
 *   and a texture list at +0x20).
 * Out: nothing.
 * Side effects: on the host first converts the file to host byte order once
 *   (skies_model_file_to_host) and skips a file already relocated; turns each nonzero offset
 *   into a guest address; registers the +0x14/+0x18 chunks (model_file_resolve_chunk), applies the +0x1C
 *   chunks' POF0 streams (model_chunk_apply_pof0) and replaces those items by the chunk bodies at +8;
 *   relocates the texture list (model_file_relocate_texture_list).
 * Confirmed: read from code; the port's byte-order swap point for model files
 *   (the development notes section 5.3), moved onto the layout-table engine in PR #63
 *   (decision 0014). Every route that shows a model runs it.
 *
 * The port's addition (decision 0026, docs/map-objects.md): with --map-objects, it first
 * shows the file, still in disc byte order, to skies_map_objects_capture, which notes it
 * when a map file edits its object list. Without the option nothing changes.
 */

/* skies: --map-objects (src/features/mapobjects/map_hook.c) */
extern void skies_map_objects_capture(void *file, unsigned int length);

void model_load_relocate_mld(Header *header)
{
    u8 *base = (u8 *)header;
    Record *record;
    OffsetList *list;
    RelocatableTable *table;
    s32 i;

    skies_map_objects_capture(header, model_length(header));
    if (!skies_model_file_to_host(header, model_length(header))) {
        return;
    }
    if (header->records == 0) {
        skies_model_file_relocated(header);
        return;
    }
    record = (Record *)(base + header->records);
    header->records = GUEST(record);
    for (i = 0; i < header->count; record++, i++) {
        if (record->pointer_08 != 0) {
            record->pointer_08 = GUEST(base + record->pointer_08);
        }
        if (record->pointer_0C != 0) {
            record->pointer_0C = GUEST(base + record->pointer_0C);
        }
        if (record->pointer_10 != 0) {
            record->pointer_10 = GUEST(base + record->pointer_10);
        }
        if (record->chunks_14 != 0) {
            list = (OffsetList *)(base + record->chunks_14);
            record->chunks_14 = GUEST(list);
            relocate_items(list, base);
            advance_chunks(list);
        }
        if (record->chunks_18 != 0) {
            list = (OffsetList *)(base + record->chunks_18);
            record->chunks_18 = GUEST(list);
            relocate_items(list, base);
            visit_chunks(list);
        }
        if (record->chunks_1C != 0) {
            list = (OffsetList *)(base + record->chunks_1C);
            record->chunks_1C = GUEST(list);
            relocate_items(list, base);
            bind_chunks(list);
        }
        if (record->table_20 != 0) {
            table = (RelocatableTable *)(base + record->table_20);
            record->table_20 = GUEST(table);
            model_file_relocate_texture_list(table, base);
        }
    }
    skies_model_file_relocated(header);
}

/* --- 0x801DB124: register the textures of a model file already in memory --- */

/*
 * Departure from the decomp: when its textures are registered, the block is shrunk to the
 * end of the model file's texture table, which is reached by host pointer arithmetic
 * on the file base instead of through a u32 (texture_cache_register_archive_texture put the table into host
 * byte order).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Resets the GX texture caches (fn_80250850), registers the archive's entries from 0
 * until texture_cache_register_archive_texture returns 0, shrinks the block (arena_resize_any_list) to the table's end
 * (its offset + 4 + count * 0x2C), relocates the model part (model_load_relocate_mld) and returns
 * the block.
 */

void *model_load_register_textures(ModelLoadRegisterTexturesResource *resource) {
    s32 index;
    u32 length;
    u32 room;

    fn_80250850();
    index = 0;
    do {
        if (texture_cache_register_archive_texture(index, resource) == 0) {
            u32 size = resource->tableOffset_10;
            u32 entriesSize = *(u32 *)((u8 *)resource + size) * 0x2C;

            size = entriesSize + size;
            room = skies_model_room(resource); /* --cigar, --dreamcast-dancer */
            length = size + 4 + room;
            resource = arena_resize_any_list(resource, length);
            break;
        }
        index++;
    } while (1);

    model_load_relocate_mld(resource);
    skies_model_loaded(resource, length, room);
    return resource;
}

/* --- 0x801DB1A4: load a model file from the ARAM resource cache and register its textures --- */

/*
 * Departure from the decomp: when its textures are registered, the block is
 * shrunk to the end of the model file's texture table, which is reached by host
 * pointer arithmetic on the file base instead of through a u32 (texture_cache_register_archive_texture put the
 * table into host byte order).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Returns null when cache entry `resourceIndex` is missing (aram_cache_has_resource). Otherwise
 * reads it back (aram_cache_read_back), resets the GX texture caches (fn_80250850), registers
 * the archive's entries from 0 until texture_cache_register_archive_texture returns 0, shrinks the block
 * (arena_resize_any_list) to the table's end (its offset + 4 + count * 0x2C), relocates the
 * model part (model_load_relocate_mld) and returns the block.
 */

void *model_load_from_aram_cache(s32 resourceIndex) {
    s32 index;
    u32 length;
    u32 room;
    ModelLoadRegisterTexturesResource *resource;

    if (aram_cache_has_resource(resourceIndex) != 0) {
        resource = aram_cache_read_back(resourceIndex);
        fn_80250850();
        index = 0;
        do {
            if (texture_cache_register_archive_texture(index, resource) == 0) {
                u32 size = resource->tableOffset_10;
                u32 entriesSize = *(u32 *)((u8 *)resource + size) * 0x2C;

                size = entriesSize + size;
                room = skies_model_room(resource); /* --cigar, --dreamcast-dancer */
                length = size + 4 + room;
                resource = arena_resize_any_list(resource, length);
                break;
            }
            index++;
        } while (1);

        model_load_relocate_mld(resource);
        skies_model_loaded(resource, length, room);
        return resource;
    }
    return 0;
}

/* --- 0x801DB244: load a model file and register its textures --- */

/*
 * Departure from the decomp: when its textures are registered, the block is shrunk to the end of the
 * model file's texture table, which is reached by host pointer arithmetic on the file
 * base instead of through a u32 (texture_cache_register_archive_texture put the table into host byte order).
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Loads the file whole (file_load_whole), resets the GX texture caches (fn_80250850) and
 * registers the archive's entries from 0 until texture_cache_register_archive_texture returns 0. The block is
 * then shrunk (arena_resize_any_list) to the table's end (its offset + 4 + count * 0x2C),
 * dropping the images, and the model part is relocated (model_load_relocate_mld). Returns the
 * block.
 */

void *model_load_with_textures(void *value) {
    s32 index;
    u32 length;
    u32 room;
    ModelLoadRegisterTexturesResource *resource;

    resource = file_load_whole(value);
    fn_80250850();
    index = 0;
    do {
        if (texture_cache_register_archive_texture(index, resource) == 0) {
            u32 size = resource->tableOffset_10;
            u32 entriesSize = *(u32 *)((u8 *)resource + size) * 0x2C;

            size = entriesSize + size;
            room = skies_model_room(resource); /* --cigar, --dreamcast-dancer */
            length = size + 4 + room;
            resource = arena_resize_any_list(resource, length);
            break;
        }
        index++;
    } while (1);

    model_load_relocate_mld(resource);
    skies_model_loaded(resource, length, room);
    return resource;
}

/* --- 0x801DB2C8: the task that loads a model file in the background and registers its textures --- */

/*
 * Departure from the decomp: the load's work record keeps its retail
 * 0x20 bytes, because model_load_start_background allocates it with the name right after it, so its
 * operation, name and model words hold guest addresses (guest.h); the model file's
 * texture table is reached by host pointer arithmetic on the file base instead of
 * through a u32 (texture_cache_register_archive_texture put it into host byte order). model_load_start_background and
 * model_load_take_background use the same layout.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * States 0/0xFE queue the read (file_request_queue_read) and go to 1; 1 takes the loaded block
 * when the read completes (file_request_take_result) and goes to 2; 2 registers archive entries
 * from the saved index, up to 1 MB of images per frame, and once texture_cache_register_archive_texture returns
 * 0 shrinks the block to the table's end (arena_resize_any_list), relocates the model
 * (model_load_relocate_mld), drops the pending-load count model_loads_pending and goes to 4 (status 1)
 * or, with a completion request, 3; 3 runs the completion (field_data_publish_memory) and goes to
 * 4; 4 waits for a cancel (to 5) or for the model to be taken (to 0xFF); 5 releases
 * the textures (texture_cache_release_archive) and frees the block; 0xFF removes the task from
 * model_load_tasks (reporting when it is missing), cancels a pending read and marks the
 * task finished.
 */

void model_load_background_task(ModelLoadBackgroundTaskTask *task)
{
    ModelLoadBackgroundTaskState *work = task->work_24;

    switch (task->state_19) {
    case 0:
    case 0xFE:
        work->operation_00 = (GuestPtr)(__UINTPTR_TYPE__)file_request_queue_read(HOST(work->name_04)); /* a request handle (request_queue.h) */
        task->state_19 = 1;
        break;

    case 1:
        if (file_request_is_complete((void *)(__UINTPTR_TYPE__)work->operation_00) == 1) {
            work->resource_08 = GUEST(file_request_take_result((void *)(__UINTPTR_TYPE__)work->operation_00));
            work->operation_00 = 0;
            task->state_19 = 2;
        }
        break;

    case 2:
    {
        s32 scanIndex = work->scanIndex_0C;
        s32 scannedSize = 0;

        while (scannedSize < 0x100000) {
            s32 size = texture_cache_register_archive_texture(scanIndex, HOST(work->resource_08));

            if (size == 0) {
                ModelLoadRegisterTexturesResource *resource = HOST(work->resource_08);
                u32 tableOffset = resource->tableOffset_10;
                u32 entriesSize =
                    *(u32 *)((u8 *)resource + tableOffset) * 0x2C;
                u32 room;

                tableOffset = entriesSize + tableOffset;
                room = skies_model_room(resource); /* --cigar, --dreamcast-dancer */
                tableOffset += 4 + room;
                work->resource_08 =
                    GUEST(arena_resize_any_list(resource, tableOffset));
                model_load_relocate_mld(HOST(work->resource_08));
                skies_model_loaded(HOST(work->resource_08), tableOffset, room);
                model_loads_pending = 0;
                if (work->completion_18 == 0) {
                    work->status_14 = 1;
                    task->state_19 = 4;
                } else {
                    task->state_19 = 3;
                }
                break;
            }

            scannedSize += size;
            scanIndex++;
        }
        work->scanIndex_0C = scanIndex;
        break;
    }

    case 3:
        field_data_publish_memory(HOST(work->resource_08), HOST(work->name_04), work->value_1C);
        work->status_14 = 1;
        task->state_19 = 4;
        break;

    case 4:
        if (work->cancel_10 == 1) {
            task->state_19 = 5;
        } else if (work->resource_08 == 0) {
            task->state_19 = 0xFF;
        }
        break;

    case 5:
        if (work->resource_08 != 0) {
            texture_cache_release_archive(HOST(work->resource_08), 0);
        }
        if (work->resource_08 != 0) {
            arena_free_list0_clone(HOST(work->resource_08));
        }
        task->state_19 = 0xFF;
        break;

    case 0xFF:
    {
        s32 index;

        for (index = 0; index < 16; index++) {
            if (((ModelLoadBackgroundTaskTask * *)&model_load_tasks)[index] == task) {
                ((ModelLoadBackgroundTaskTask * *)&model_load_tasks)[index] = 0;
                break;
            }
        }
        if (index >= 16) {
            debug_print_compiled_out(model_load_background_message);
        }
        if (work->operation_00 != 0) {
            file_request_cancel_owner((void *)(__UINTPTR_TYPE__)work->operation_00);
        }
        task->flags_18 |= 0x40;
        break;
    }
    }
}

/* --- 0x801DB528: take a background-loaded model file --- */

/*
 * Departure from the decomp: the
 * load's work record keeps its retail 0x20 bytes (model_load_start_background), so its model word at
 * +0x8 holds a guest address (guest.h); a host pointer would move the status word.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Returns null for a task not in model_load_tasks or still loading. Once loaded (status
 * 1) returns the model and clears the work record's word, which lets the task finish.
 */

void *model_load_take_background(ModelLoadTakeBackgroundTask *task)
{
    s32 index;
    void *result;
    ModelLoadTakeBackgroundState *state;

    for (index = 0; index < 16; index++) {
        if (((ModelLoadTakeBackgroundTask * *)&model_load_tasks)[index] == task) {
            break;
        }
    }

    if (index >= 16) {
        return 0;
    }

    state = task->state_24;
    result = 0;
    if (state->status_14 == 1) {
        result = HOST(state->result_08);
        state->result_08 = 0;
    }
    return result;
}

/* --- 0x801DB5F8: a background load's status --- */

s32 model_load_background_status(ModelLoadBackgroundStatusTask *task)
{
    s32 index;

    for (index = 0; index < 16; index++) {
        if (((ModelLoadBackgroundStatusTask * *)&model_load_tasks)[index] == task) {
            break;
        }
    }

    if (index >= 16) {
        return 0;
    }

    return task->state_24->status_14;
}

/* --- 0x801DB6B0: the background-load flag model_loads_pending, cleared once no load is left --- */

s32 model_load_background_flag(void)
{
    s32 index;

    for (index = 0; index < 16; index++) {
        if (model_load_tasks[index] != 0) {
            break;
        }
    }

    if (index >= 16) {
        model_loads_pending = 0;
    }
    return model_loads_pending;
}

/* --- 0x801DB764: ask a background load to cancel --- */

void model_load_cancel_background(ModelLoadCancelBackgroundTask *task)
{
    s32 index;

    for (index = 0; index < 16; index++) {
        if (((ModelLoadCancelBackgroundTask * *)&model_load_tasks)[index] == task) {
            break;
        }
    }

    if (index < 16) {
        task->state_24->cancel_10 = 1;
    }
}

/* --- 0x801DB818: start loading a model file in the background --- */

/*
 * Departure from the decomp: the work record keeps its retail 0x20 bytes with the name right after
 * it in the same allocation (0x29 + the name's length), so its operation, name and
 * model words hold guest addresses (guest.h) and its completion word is an s32; host
 * pointers would make the record 0x30 bytes and put the name over its fields.
 * model_load_background_task and model_load_take_background use the same layout.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Takes the first free slot of the 16-entry task table model_load_tasks (reporting when
 * none is free), creates the task (task_create_after_parent with model_load_background_task), allocates its work
 * record (reporting a failure), copies the name after it, clears the operation,
 * cancel, status and completion words, bumps the pending-load count model_loads_pending and
 * returns the task.
 */

ModelLoadStartBackgroundTask *model_load_start_background(void *owner, char *name)
{
    ModelLoadStartBackgroundTask *task;
    s32 index;

    for (index = 0; index < 16; index++) {
        if (((ModelLoadStartBackgroundTask * *)&model_load_tasks)[index] == 0) {
            break;
        }
    }

    if (index >= 16) {
        debug_print_compiled_out(model_load_start_background_message1);
    }

    task = task_create_after_parent(owner, model_load_background_task);
    ((ModelLoadStartBackgroundTask * *)&model_load_tasks)[index] = task;
    task->state_24 = arena_allocate_counted_flagged_list0(1, strlen(name) + 0x29);
    if (task->state_24 == 0) {
        debug_print_compiled_out(model_load_start_background_message2);
    }

    task->state_24->name_04 = GUEST((char *)task->state_24 + 0x20);
    fn_8025F120(HOST(task->state_24->name_04), name);
    task->state_24->operation_00 = 0;
    task->state_24->cancel_10 = 0;
    task->state_24->status_14 = 0;
    task->state_24->completion_18 = 0;
    model_loads_pending++;
    return task;
}

/* --- 0x801DB9B4: end every background load task --- */

void model_load_end_background_tasks(void)
{
    s32 i;
    for (i = 0; i < 16; i++) {
        if (model_load_tasks[i] != 0) {
            task_release(model_load_tasks[i]);
        }
    }
}

/* --- 0x801DBA0C: reset the background model-load task table --- */

/*
 * Departure from the decomp: model_load_tasks is the 16-entry task pointer table (model_load_start_background,
 * model_load_background_task, model_load_take_background, model_load_background_status, model_load_background_flag, model_load_cancel_background, model_load_end_background_tasks), 0x80
 * bytes on the host (config/retail_data.json), so its slots are cleared as null
 * pointers, where the decomp's sixteen u32 stores cleared only the first 0x40 bytes
 * and left tasks 8..15 standing.
 * Port rule: preserve retail ABI and data assumptions.
 *
 * Clears all sixteen slots.
 */

void model_load_reset_task_table(void) {
    model_load_tasks[0] = 0;
    model_load_tasks[1] = 0;
    model_load_tasks[2] = 0;
    model_load_tasks[3] = 0;
    model_load_tasks[4] = 0;
    model_load_tasks[5] = 0;
    model_load_tasks[6] = 0;
    model_load_tasks[7] = 0;
    model_load_tasks[8] = 0;
    model_load_tasks[9] = 0;
    model_load_tasks[10] = 0;
    model_load_tasks[11] = 0;
    model_load_tasks[12] = 0;
    model_load_tasks[13] = 0;
    model_load_tasks[14] = 0;
    model_load_tasks[15] = 0;
}
