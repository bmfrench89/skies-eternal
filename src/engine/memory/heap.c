/*
 * The game's heap allocator: a copy of the SDK's OSAlloc in the game's own code
 * (retail 0x80005600-0x80005D98), on host pointers. heap.h describes the layouts and
 * the red zones of AddressSanitizer builds; the decomp's porting rules entries are
 * "ABI and data assumptions to preserve now" and "Volatile current heap index —
 * heap_current_index". The development notes list what each function changed from its
 * decomp unit.
 *
 * Up to N heap descriptors sit at the start of the arena. A heap is a list of free
 * cells and a list of allocated cells, each cell 32-byte aligned with a 0x20-byte
 * header; allocation is first fit, or best fit when heap_best_fit is set, splitting
 * off the rest when at least 0x60 bytes remain; freeing coalesces with free
 * neighbours.
 *
 * Functions are in retail address order and keep their address names until the
 * callers are renamed with them (decision 0021).
 */

#include "heap.h"

extern char heap_check_messages[]; /* the heap check's report formats */
extern u32 heap_best_fit;    /* non-zero: best fit; zero: first fit */
/* The current heap index. Retail treats it as volatile: stores are re-read at once
. */
extern volatile s32 heap_current_index;

extern void OSReport(const char *, ...);
extern void *memset(void *dest, int value, u32 size);
extern char *getenv(const char *name);
extern void abort(void);
extern void skies_log(int level, const char *module, const char *format, ...);
/* Waits for aurora when the block holds memory handed to it since its last drain (src/sdk/gx_sync.cpp). */
extern void skies_gx_drain_before_free(const void *block, __SIZE_TYPE__ size);
/* --fps: a block freed while a tick's pictures may still read it (src/features/graphics/frame_rate.c). */
extern void skies_frame_rate_note_free(const void *block, u32 size);
/* Texture identities over the block are made again (src/sdk/gx_objects.c). */
extern void skies_gx_memory_written(const void *data, __SIZE_TYPE__ size);

char *skies_heap_arena_lo;
char *skies_heap_arena_hi;

/* --- 0x80005600: check a heap (OSCheckHeap) --- */

static int outside_arena(const HeapCell *cell)
{
    return (const char *)cell < skies_heap_arena_lo || (const char *)cell >= skies_heap_arena_hi;
}

static int misaligned(const HeapCell *cell)
{
    return ((uintptr_t)cell & (HEAP_ALIGNMENT - 1)) != 0;
}

/*
 * Walks heap `heap`'s allocated and free lists and returns the free payload in
 * bytes, or -1 after reporting the first inconsistency. The report formats and
 * their line numbers are retail's (the strings at heap_check_messages).
 */
HEAP_UNSANITIZED s32 heap_check(s32 heap)
{
    HeapDescriptor *handle;
    HeapCell *cell;
    char *error = heap_check_messages;
    s32 total = 0;
    s32 payload = 0;

    if (heap_descriptors == 0) {
        OSReport(error + 0x80, 0x479);
        return -1;
    }
    if ((heap < 0) || (heap >= heap_descriptor_count)) {
        OSReport(error + 0xA4, 0x47A);
        return -1;
    }
    handle = &heap_descriptors[heap];
    if (handle->size < 0) {
        OSReport(error + 0xDC, 0x47D);
        return -1;
    }

    if ((handle->allocated != 0) && (handle->allocated->previous != 0)) {
        OSReport(error + 0x104, 0x47F);
        return -1;
    }
    for (cell = handle->allocated; cell != 0; cell = cell->next) {
        if (outside_arena(cell)) {
            OSReport(error + 0x154, 0x482);
            return -1;
        }
        if (misaligned(cell)) {
            OSReport(error + 0x194, 0x483);
            return -1;
        }
        if ((cell->next != 0) && (cell->next->previous != cell)) {
            OSReport(error + 0x1CC, 0x484);
            return -1;
        }
        if ((u32)cell->size < HEAP_MIN_CELL) {
            OSReport(error + 0x218, 0x485);
            return -1;
        }
        if ((cell->size & 0x1F) != 0) {
            OSReport(error + 0x24C, 0x486);
            return -1;
        }
        total += cell->size;
        if ((total <= 0) || (total > handle->size)) {
            OSReport(error + 0x28C, 0x489);
            return -1;
        }
    }

    if ((handle->free != 0) && (handle->free->previous != 0)) {
        OSReport(error + 0x2C8, 0x491);
        return -1;
    }
    for (cell = handle->free; cell != 0; cell = cell->next) {
        if (outside_arena(cell)) {
            OSReport(error + 0x154, 0x494);
            return -1;
        }
        if (misaligned(cell)) {
            OSReport(error + 0x194, 0x495);
            return -1;
        }
        if ((cell->next != 0) && (cell->next->previous != cell)) {
            OSReport(error + 0x1CC, 0x496);
            return -1;
        }
        if ((u32)cell->size < HEAP_MIN_CELL) {
            OSReport(error + 0x218, 0x497);
            return -1;
        }
        if ((cell->size & 0x1F) != 0) {
            OSReport(error + 0x24C, 0x498);
            return -1;
        }
        if ((cell->next != 0) && ((char *)cell + cell->size >= (char *)cell->next)) {
            OSReport(error + 0x310, 0x499);
            return -1;
        }
        total += cell->size;
        payload += cell->size - HEAP_HEADER_SIZE;
        if ((total <= 0) || (total > handle->size)) {
            OSReport(error + 0x28C, 0x49D);
            return -1;
        }
    }

    if (total != handle->size) {
        OSReport(error + 0x370, 0x4A4);
        return -1;
    }
    return payload;
}

/*
 * Debug aid, off unless the SKIES_HEAP_CHECK environment variable is set: after
 * every allocation and free, check every heap with the routine above and stop at
 * the first operation that leaves one inconsistent, naming it. The red zones catch
 * an instrumented write past a block; this also catches a free to the wrong heap, a
 * double free and a write by uninstrumented code (a DVD read, for one).
 */
HEAP_UNSANITIZED void skies_heap_debug_check(const char *operation, s32 heap, void *block, u32 size)
{
    static int enabled = -1;
    s32 i;

    if (enabled < 0) {
        enabled = getenv("SKIES_HEAP_CHECK") != 0;
    }
    if (!enabled) {
        return;
    }
    for (i = 0; i < heap_descriptor_count; i++) {
        if (heap_descriptors[i].size >= 0 && heap_check(i) < 0) {
            skies_log(4, "skies::heap", "heap %d is inconsistent after %s(heap %d, %p, 0x%X)", i, operation, heap,
                      block, size);
            abort();
        }
    }
}

/* --- 0x80005954: destroy a heap (OSDestroyHeap) --- */

/*
 * Marks descriptor `pool_index` free (size -1), the marker heap_create looks for.
 */
HEAP_UNSANITIZED void heap_destroy(s32 pool_index)
{
    heap_descriptors[pool_index].size = -1;
}

/* --- 0x80005968: create a heap (OSCreateHeap) --- */

/*
 * heap_create: creates a game heap over a memory range (OSCreateHeap in the game's allocator).
 *
 * Game: boot (game_boot) makes the game's heaps with it right after heap_init_descriptors places the
 *   descriptors; every later allocation in the game comes from one of them.
 * In: start, end (the range, rounded inward to 32 bytes); the descriptor table heap_descriptors and
 *   its count heap_descriptor_count from heap_init_descriptors.
 * Out: the heap index, or -1 when every descriptor is in use.
 * Side effects: fills the first free descriptor (size >= 0 marks it used) with one free cell
 *   spanning the range and an empty allocated list; poisons the range in debug builds (heap.h).
 * Confirmed: read from code; the heap's host contract (indices, zeroed allocation, 32-byte
 *   alignment, volatile current index) is the development notes 5.4 "Game heap".
 */
HEAP_UNSANITIZED s32 heap_create(void *start, void *end)
{
    HeapDescriptor *heap = heap_descriptors;
    char *aligned_start = HEAP_ROUND_UP(start);
    char *aligned_end = HEAP_ROUND_DOWN(end);
    s32 i;

    for (i = 0; i < heap_descriptor_count; heap++, i++) {
        if (heap->size < 0) {
            HeapCell *cell = (HeapCell *)aligned_start;

            heap->size = (s32)(aligned_end - aligned_start);
            cell->previous = 0;
            cell->next = 0;
            cell->size = heap->size;
            heap->free = cell;
            heap->allocated = 0;
            HEAP_POISON(aligned_start, aligned_end - aligned_start);
            return i;
        }
    }
    return -1;
}

/* --- 0x800059D4: place the descriptors (OSInitAlloc) --- */

/*
 * heap_init_descriptors: places the game heaps' descriptor table at the start of the arena (OSInitAlloc).
 *
 * Game: the first step of the game's memory setup at boot (game_boot passes 5 heaps).
 * In: arenaStart, arenaEnd, heapCount.
 * Out: the 32-byte aligned address after the descriptors, where the heaps go.
 * Side effects: sets heap_descriptors (descriptor table) and heap_descriptor_count (count), marks every
 *   descriptor unused (size -1), sets the current heap index heap_current_index to -1 (volatile,
 *   porting rules "Volatile current heap index"), and records the arena bounds in
 *   skies_heap_arena_lo/hi (retail's u32s heap_arena_start_retail/heap_arena_end_retail).
 * Confirmed: read from code; the development notes 5.4 "Game heap".
 */
HEAP_UNSANITIZED void *heap_init_descriptors(void *arenaStart, void *arenaEnd, s32 heapCount)
{
    s32 index;

    heap_descriptors = arenaStart;
    heap_descriptor_count = heapCount;
    for (index = 0; index < heap_descriptor_count; index++) {
        HeapDescriptor *heap = &heap_descriptors[index];
        heap->size = -1;
        heap->free = heap->allocated = 0;
    }
    heap_current_index = -1;

    skies_heap_arena_lo = HEAP_ROUND_UP((char *)heap_descriptors + heapCount * sizeof(HeapDescriptor));
    skies_heap_arena_hi = HEAP_ROUND_DOWN(arenaEnd);
    return skies_heap_arena_lo;
}

/* --- 0x80005A44: set the current heap (OSSetCurrentHeap) --- */

/* Sets the current heap index and returns the previous one
   (cf. Dolphin OSSetCurrentHeap). */
int heap_set_current(int heap_index) {
    int old = heap_current_index;
    heap_current_index = heap_index;
    return old;
}

/* --- 0x80005A54: shrink an allocation in place --- */

/*
 * Shrinks `allocation` in heap `pool_index` to `size` bytes. Returns 0 when the
 * block is smaller than that, the block unchanged when the tail would be under
 * 0x60 bytes, and otherwise frees the tail and returns the block.
 */
HEAP_UNSANITIZED void *heap_shrink_allocation(s32 pool_index, void *allocation, s32 size)
{
    HeapDescriptor *heap = &heap_descriptors[pool_index];
    s32 aligned_size = (size + 0x3F) & ~0x1F;
    HeapCell *cell = (HeapCell *)((char *)allocation - HEAP_HEADER_SIZE);
    s32 remainder = cell->size - aligned_size;
    HeapCell *tail;

    if (remainder < 0) {
        return 0;
    }
    if ((u32)remainder < HEAP_MIN_SPLIT) {
        return allocation;
    }
    cell->size = aligned_size;
    tail = (HeapCell *)((char *)cell + aligned_size);
    HEAP_POISON((char *)allocation + size, (char *)tail + remainder - ((char *)allocation + size));
    tail->size = remainder;
    heap->free = heap_insert_free_cell(heap->free, tail);
    return (char *)cell + HEAP_HEADER_SIZE;
}

/* --- 0x80005AD8: free (OSFreeToHeap) --- */

HEAP_UNSANITIZED static inline HeapCell *ExtractCell(HeapCell *list, HeapCell *cell)
{
    if (cell->next != 0) {
        cell->next->previous = cell->previous;
    }
    if (cell->previous == 0) {
        return cell->next;
    }
    cell->previous->next = cell->next;
    return list;
}

/*
 * heap_free: frees a block back to a game heap (OSFreeToHeap).
 *
 * Game: every release of game memory ends here (the tracked-arena free arena_free_tracked among
 *   others): model and texture files when a scene unloads, task payloads, work blocks.
 * In: heapIndex, allocation (the block; its 0x20-byte cell header sits just before it).
 * Out: nothing.
 * Side effects: first, settles the GX array copies taken from the block (skies_gx_arrays_freeing,
 *   src/sdk/gx_draw.c); when the block holds a texture, TLUT or array handed to aurora since its
 *   last drain, drains pending GX commands (skies_gx_drain_before_free), since aurora reads
 *   them later than the console's GPU; under --fps, has the block copied
 *   (skies_frame_rate_note_free), since the tick's extra pictures decode its GX stream
 *   again after the free; marks the block written (skies_gx_memory_written), so texture
 *   identities over it are made again once its next owner fills it; unlinks the cell from
 *   the allocated list and merges it into the free list (heap_insert_free_cell); poisons the cell in debug builds.
 * Confirmed: the GX drain came from ASan runs where draws read freed game memory (commit
 *   8b9aef8, the development notes "Host runtime and aurora"); it became conditional for the
 *   CPU plan's item 11 (docs/perf.md), checked by SKIES_SHADOW=frees; a temporary print of every
 *   free here (address, size, caller) found the texture-scroll use-after-free at frame ~30954
 *   (PR #46; the development notes). The --fps copy: --fps 120 runs
 *   counting the blocks freed each tick and how many the tick's stream read (about 0 to 10
 *   of hundreds), the development notes "Prototype results".
 */
HEAP_UNSANITIZED void heap_free(s32 heapIndex, void *allocation)
{
    HeapDescriptor *heap;
    HeapCell *cell;

    cell = (HeapCell *)((char *)allocation - 0x20);
    skies_gx_drain_before_free(allocation, cell->size - HEAP_HEADER_SIZE);
    heap = &heap_descriptors[heapIndex];
    skies_frame_rate_note_free(allocation, cell->size - HEAP_HEADER_SIZE);
    skies_gx_memory_written(allocation, cell->size - HEAP_HEADER_SIZE);

    HEAP_POISON(cell, cell->size);
    heap->allocated = ExtractCell(heap->allocated, cell);
    heap->free = heap_insert_free_cell(heap->free, cell);
    skies_heap_debug_check("free", heapIndex, allocation, 0);
}

/* --- 0x80005B50: allocate zero-filled memory --- */

/* Allocates `size` bytes from heap `pool_index` and zero-fills them.
   Returns the block or null. */
void *heap_allocate_zeroed(s32 pool_index, u32 size) {
    void *allocation = heap_allocate(pool_index, size);

    if (allocation != 0) {
        memset(allocation, 0, size);
    }

    return allocation;
}

/* --- 0x80005B9C: allocate (OSAllocFromHeap) --- */

HEAP_UNSANITIZED static inline HeapCell *AddCellToFront(HeapCell *list, HeapCell *cell)
{
    cell->next = list;
    cell->previous = 0;
    if (list != 0) {
        list->previous = cell;
    }
    return cell;
}

/*
 * heap_allocate: allocates a block from a game heap (OSAllocFromHeap).
 *
 * Game: the allocator under every game allocation (heap_allocate_zeroed zeroes on top of it).
 * In: heapIndex, size; heap_best_fit selects best fit (set) or first fit (clear).
 * Out: the block (just after its 0x20-byte cell header), or null when no free cell fits.
 * Side effects: rounds the size up to 32 bytes plus the header; splits the cell when 0x60 bytes
 *   or more remain, else takes it whole; puts the cell at the front of the allocated list;
 *   unpoisons the caller's size in debug builds.
 * Confirmed: read from code; the development notes 5.4 "Game heap" (the cell struct here
 *   has real pointers where heap_create's retail code wrote s32 words, section 3).
 */
HEAP_UNSANITIZED void *heap_allocate(s32 heapIndex, u32 size)
{
    u32 requested = size;
    HeapDescriptor *heap;
    HeapCell *cell;
    HeapCell *newCell;
    s32 leftoverSize;

    heap = &heap_descriptors[heapIndex];
    size = (size + 0x3F) & ~0x1F;

    if (heap_best_fit != 0) {
        HeapCell *bestCell = 0;
        s32 bestLeftover = 0x7FFFFFFF;

        for (cell = heap->free; cell != 0; cell = cell->next) {
            if ((s32)size <= cell->size) {
                leftoverSize = cell->size - size;
                if (bestLeftover > leftoverSize) {
                    bestLeftover = leftoverSize;
                    bestCell = cell;
                }
            }
        }
        cell = bestCell;
    } else {
        for (cell = heap->free; cell != 0; cell = cell->next) {
            if ((s32)size <= cell->size) {
                break;
            }
        }
    }

    if (cell == 0) {
        return 0;
    }

    leftoverSize = cell->size - size;
    if ((u32)leftoverSize < 0x60) {
        heap->free = ExtractCell(heap->free, cell);
    } else {
        cell->size = size;
        newCell = (HeapCell *)((char *)cell + size);
        newCell->size = leftoverSize;
        newCell->previous = cell->previous;
        newCell->next = cell->next;
        if (newCell->next != 0) {
            newCell->next->previous = newCell;
        }
        if (newCell->previous != 0) {
            newCell->previous->next = newCell;
        } else {
            heap->free = newCell;
        }
    }

    heap->allocated = AddCellToFront(heap->allocated, cell);
    HEAP_UNPOISON((char *)cell + 0x20, requested);
    skies_heap_debug_check("alloc", heapIndex, (char *)cell + 0x20, requested);
    return (char *)cell + 0x20;
}

/* --- 0x80005CEC: insert a cell into a free list, coalescing --- */

/* Inserts `cell` into the address-ordered free list `list`, merging it with the free
   cell after it and the one before it when they touch. Returns the list's head.
   It reads and writes cell headers, so it runs uninstrumented under AddressSanitizer. */
HEAP_UNSANITIZED HeapCell *heap_insert_free_cell(HeapCell *list, HeapCell *cell)
{
    HeapCell *previous;
    HeapCell *next;

    for (next = list, previous = 0; next != 0;
         previous = next, next = next->next) {
        if (cell <= next) {
            break;
        }
    }

    cell->next = next;
    cell->previous = previous;
    if (next != 0) {
        next->previous = cell;
        if ((char *)cell + cell->size == (char *)next) {
            cell->size += next->size;
            next = next->next;
            cell->next = next;
            if (next != 0) {
                next->previous = cell;
            }
        }
    }

    if (previous != 0) {
        previous->next = cell;
        if ((char *)previous + previous->size == (char *)cell) {
            previous->size += cell->size;
            previous->next = next;
            if (next != 0) {
                next->previous = previous;
            }
        }
        return list;
    }

    return cell;
}
