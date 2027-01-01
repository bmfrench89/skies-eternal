/*
 * GX texture and TLUT object adapters, and the GX calls whose SDK form differs
 * from aurora's.
 *
 * The game keeps GXTexObj (0x20 bytes) and GXTlutObj (0x0C bytes) in GameCube-sized
 * storage, often inside its own structures, and may copy them by value. Aurora's
 * objects are larger (0x40 and 0x28), and aurora gives each initialized texture
 * object an ID it caches uploads by, so they must persist. Each object the game
 * initializes therefore gets an aurora object in a pool, and the game's storage
 * holds a tag and the pool index:
 *
 * - init on storage already tagged by the same address reuses that entry, so the
 *   pool grows only with the number of distinct addresses the game uses;
 * - storage whose tag was overwritten (a stack object between calls, the default
 *   texture object that retail lays over a light object) reuses the entry its
 *   address owned before, found by address, so the pool stays at the number of
 *   addresses: without it, every textured draw added an entry (millions in an hour,
 *   gigabytes of memory on the Windows PC);
 * - a byte copy carries the tag, so loading a copy loads the original's entry;
 *   changing a copy (its LOD) first gives it an entry of its own.
 *
 * No game code reads the hardware fields of these objects directly; it goes through
 * the SDK calls adapted here.
 *
 * Texture copies. Aurora keeps a GXCopyTex result in a GPU texture registered by its
 * destination address and samples that texture whenever a texture object points
 * there; RAM is never written. When the game later reuses that memory for something
 * else (a texture read from the disc, say), aurora would still show the old copy.
 * The adapter therefore writes a signature at the destination, as the console's copy
 * overwrites it, and loading a texture object whose data is a copy destination with
 * the signature gone drops aurora's copy, so the RAM content is drawn. A copy whose
 * pixels do not fill its destination is placed as the console places it, from the
 * texture's first texel (src/sdk/gx_copy.cpp).
 */

#include "bridge.h"
#include "../features/savestate/save_state.h"
#include "platform.h"

#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <dolphin/gx/GXAurora.h>
#include <dolphin/gx/GXExtra.h>
#include <dolphin/gx/GXGet.h>
#include <dolphin/os/OSCache.h>

#define TEX_TAG 0x534B5458u  /* "SKTX" */
#define COPY_TAG 0x534B4350u /* "SKCP" */
#define MAX_COPIES 64
#define TLUT_TAG 0x534B544Cu /* "SKTL" */

typedef struct TexLod {
    GXTexFilter min_filter;
    GXTexFilter mag_filter;
    f32 min_lod;
    f32 max_lod;
    f32 lod_bias;
    GXBool bias_clamp;
    GXBool edge_lod;
    GXAnisotropy max_aniso;
} TexLod;

/* Everything that makes up a texture object's state, from the calls that set it: two
 * objects with equal keys are the same object to aurora. No padding, so memcmp compares. */
typedef struct TexKey {
    const void *data;
    u32 format;
    u16 width;
    u16 height;
    u8 wrap_s;
    u8 wrap_t;
    u8 mipmap;
    u8 kind; /* 1 GXInitTexObj, 2 GXInitTexObjCI */
    u32 tlut;
    u32 lod_set; /* GXInitTexObjLOD since the init; the raw arguments follow */
    u32 min_filter;
    u32 mag_filter;
    u32 min_lod_bits;
    u32 max_lod_bits;
    u32 lod_bias_bits;
    u32 bias_clamp;
    u32 edge_lod;
    u32 max_aniso;
    u32 unused;
} TexKey;

typedef struct TlutKey {
    const void *data;
    u32 format;
    u32 entries;
} TlutKey;

/* memcmp and key_hash read every byte, so neither key may have padding. */
_Static_assert(sizeof(TexKey) == sizeof(void *) + 56, "TexKey has padding");
_Static_assert(sizeof(TlutKey) == sizeof(void *) + 8, "TlutKey has padding");

typedef struct TexEntry {
    const void *owner;
    GXTexObj obj;
    TexLod lod; /* aurora has no GXGetTexObjLODAll; kept for fn_80250228 */
    TexKey key;
} TexEntry;

typedef struct TlutEntry {
    const void *owner;
    GXTlutObj obj;
    TlutKey key;
} TlutEntry;

/* A pool that grows by doubling; entries move, which is fine because aurora copies
 * an object's state when it is loaded. */
typedef struct Pool {
    void *entries;
    u32 count;
    u32 capacity;
    size_t size;
    const char *what;
} Pool;

static Pool tex_pool = {NULL, 0, 0, sizeof(TexEntry), "texture objects"};
static Pool tlut_pool = {NULL, 0, 0, sizeof(TlutEntry), "TLUT objects"};

static void *pool_at(Pool *pool, u32 index) { return (char *)pool->entries + (size_t)index * pool->size; }

static u32 pool_add(Pool *pool) {
    if (pool->count == pool->capacity) {
        u32 capacity = pool->capacity ? pool->capacity * 2 : 1024;
        void *entries = realloc(pool->entries, (size_t)capacity * pool->size);
        if (entries == NULL) {
            skies_log(SKIES_LOG_FATAL, "skies::gx", "out of memory for %u %s", capacity, pool->what);
            skies_exit(1);
        }
        pool->entries = entries;
        pool->capacity = capacity;
    }
    memset(pool_at(pool, pool->count), 0, pool->size);
    return pool->count++;
}

/*
 * The entry each address of the game's storage last owned, so that init on storage
 * whose tag was overwritten reuses it (open addressing on the address, doubling at
 * half full). Without it, a stack object (material_bind_list_texture's GXTexObj, the
 * TLUT its palette upload builds) added an entry for every textured draw, and the
 * default texture object, which retail lays over simple_light1_gx_light0 (material.c),
 * one each time the light was set up.
 */
typedef struct Owners {
    const void **address;
    u32 *index;
    u32 capacity;
    u32 used;
} Owners;

static Owners tex_owners;
static Owners tlut_owners;

/*
 * Texture identity (docs/perf.md, item 2). The game builds a texture object for every
 * textured draw (material_bind_list_texture's is on the stack), and each init gives
 * aurora a new object id, so aurora found every bind's texture again by hashing all of
 * its bytes. GXLoadTexObj and GXLoadTlut here instead give an object whose state (the
 * init and LOD arguments) matches an earlier one's the earlier identity, as long as no
 * byte of its texture was written since that identity was made, and aurora reuses the
 * texture it cached.
 *
 * Writes are tracked by page (4 KB, hashed into a fixed table, so an alias only marks
 * more): each write takes the next value of a clock and stamps its pages with it, and an
 * identity made at clock value S stays good while every page of its range has a stamp of
 * at most S. Writes reach the table from the data cache calls (DCFlushRange, DCStoreRange,
 * DCInvalidateRange and their kin, which the game calls after writing memory the GPU
 * reads, and before a DMA fills it), from heap_free, disc reads, ARAM reads and texture
 * copies (skies_gx_memory_written). A writer that does none of these would leave a stale
 * texture: SKIES_SHADOW=textures hashes the bytes on every reuse and stops on the first
 * that changed. SKIES_TEXTURE_IDENTITY=0 turns the reuse off.
 */
#define WRITE_PAGE_SHIFT 12
#define WRITE_PAGES (1u << 16)

static _Atomic(unsigned long long) written_pages[WRITE_PAGES];
static _Atomic(unsigned long long) write_clock;

void skies_gx_memory_written(const void *data, size_t size) {
    uintptr_t first, last, page;
    unsigned long long stamp;
    if (data == NULL || size == 0) {
        return;
    }
    stamp = atomic_fetch_add_explicit(&write_clock, 1, memory_order_relaxed) + 1;
    first = (uintptr_t)data >> WRITE_PAGE_SHIFT;
    last = ((uintptr_t)data + (size - 1)) >> WRITE_PAGE_SHIFT;
    if (last - first >= WRITE_PAGES) {
        last = first + WRITE_PAGES - 1;
    }
    for (page = first; page <= last; page++) {
        _Atomic(unsigned long long) *slot = &written_pages[page & (WRITE_PAGES - 1)];
        unsigned long long old = atomic_load_explicit(slot, memory_order_relaxed);
        while (old < stamp && !atomic_compare_exchange_weak_explicit(slot, &old, stamp, memory_order_relaxed,
                                                                     memory_order_relaxed)) {
        }
    }
}

static void cache_range_written(const void *data, u32 size) { skies_gx_memory_written(data, size); }

/* Whether no page of [data, data + size) was written after clock value `since`. */
static int unwritten_since(const void *data, size_t size, unsigned long long since) {
    uintptr_t first = (uintptr_t)data >> WRITE_PAGE_SHIFT;
    uintptr_t last = ((uintptr_t)data + (size - 1)) >> WRITE_PAGE_SHIFT;
    uintptr_t page;
    if (last - first >= WRITE_PAGES) {
        last = first + WRITE_PAGES - 1;
    }
    for (page = first; page <= last; page++) {
        if (atomic_load_explicit(&written_pages[page & (WRITE_PAGES - 1)], memory_order_relaxed) > since) {
            return 0;
        }
    }
    return 1;
}

/*
 * Memory handed to aurora (docs/perf.md, item 11). heap_free used to wait for aurora's
 * FIFO processor to finish every command before each free, since a command may still
 * read a texture or array in the block; a tick frees hundreds of blocks and its commands
 * read a few. Every pointer aurora reads goes through here: vertex and matrix arrays
 * (gx_draw.c's set_array), textures and TLUTs (their loads below). Each marks its pages
 * with the number of drains so far; a drain counts one more and marks again what is still
 * bound, which later commands may read without being handed it again. A free waits only
 * when a page of its block carries a count from the last drain on (skies_gx_drain_before_free,
 * src/sdk/gx_sync.cpp). Pages are hashed into a fixed table, so an alias only waits more.
 *
 * While gx_draw.c holds commands back from aurora (late array copies, filled at the next
 * frame end or GXDrawDone), a free must not drain them: that would read the late arrays
 * early. When the hold begins the count steps on (and what is bound is marked again), so a
 * free can tell a block handed to the held commands (which still needs a full drain) from
 * one handed only to commands aurora already has, which waits for those alone
 * (skies_gx_handed_since_hold, skies_gx_published_drained).
 */
static u32 handed_pages[WRITE_PAGES];
static u32 drain_count = 1;
static u32 pending_mark = 1;         /* pages marked from here on may still be read */
static u32 hold_mark = UINT32_MAX;   /* the count when the hold began */
static u32 drains;                   /* drains finished (skies_gx_drains) */

/*
 * SKIES_SHADOW=rewrites: every range handed to aurora is hashed when handed and again at the
 * next drain, which logs a range the game rewrote in between, with the frame and the
 * address of the code that handed it. Aurora reads such a range whenever its FIFO processor
 * gets there, so what it draws depends on thread timing (the small arrays are settled
 * instead by gx_draw.c's copies).
 */
typedef struct {
    const void *data;
    size_t size;
    u64 hash;
    const void *caller;
    bool along; /* handed while aurora reads along */
} HandedRange;
static int rewrites_shadow = -1;
static HandedRange *handed_ranges;
static u32 handed_range_count;
static u32 handed_range_capacity;

static u64 content_hash(const void *data, size_t size);

static void note_handed_range(const void *data, size_t size, const void *caller) {
    if (handed_range_count == handed_range_capacity) {
        u32 capacity = handed_range_capacity ? handed_range_capacity * 2 : 1024;
        HandedRange *grown = realloc(handed_ranges, capacity * sizeof(*grown));
        if (grown == NULL) {
            return;
        }
        handed_ranges = grown;
        handed_range_capacity = capacity;
    }
    handed_ranges[handed_range_count++] =
        (HandedRange){.data = data, .size = size, .hash = content_hash(data, size), .caller = caller,
                      .along = skies_gx_reading_along() != 0};
}

/* At every drain (gx_draw.c's drain hook), under SKIES_SHADOW=rewrites. */
void skies_gx_check_rewrites(void) {
    static u32 logged;
    for (u32 i = 0; i < handed_range_count; i++) {
        const HandedRange *range = &handed_ranges[i];
        if (range->data != NULL && content_hash(range->data, range->size) != range->hash && logged < 2000) {
            logged++;
            skies_log(SKIES_LOG_WARNING, "skies::gx",
                      "SKIES_SHADOW=rewrites: frame %u: %p (0x%zX bytes), handed by %p, changed before the drain%s",
                      skies_vi_frames(), range->data, range->size, range->caller,
                      range->along ? ", while aurora was reading along" : "");
        }
    }
    handed_range_count = 0;
}

/* heap_free is about to free a block: its ranges are not checked (the free drains first when
 * they were handed since the last port drain). */
void skies_gx_rewrites_freeing(const void *block, size_t size) {
    const uintptr_t begin = (uintptr_t)block;
    for (u32 i = 0; i < handed_range_count; i++) {
        HandedRange *range = &handed_ranges[i];
        if (range->data != NULL && (uintptr_t)range->data < begin + size &&
            (uintptr_t)range->data + range->size > begin) {
            range->data = NULL;
        }
    }
}

void skies_gx_hand(const void *data, size_t size) {
    uintptr_t first, last, page;
    if (data == NULL || size == 0) {
        return;
    }
    if (rewrites_shadow < 0) {
        const char *shadow = getenv("SKIES_SHADOW");
        rewrites_shadow = shadow != NULL && strstr(shadow, "rewrites") != NULL;
    }
    if (rewrites_shadow) {
        note_handed_range(data, size, __builtin_return_address(0));
    }
    skies_barrier_note(data, size);
    first = (uintptr_t)data >> WRITE_PAGE_SHIFT;
    last = ((uintptr_t)data + (size - 1)) >> WRITE_PAGE_SHIFT;
    if (last - first >= WRITE_PAGES) {
        last = first + WRITE_PAGES - 1;
    }
    for (page = first; page <= last; page++) {
        handed_pages[page & (WRITE_PAGES - 1)] = drain_count;
    }
}

static int handed_from(const void *data, size_t size, u32 mark) {
    uintptr_t first, last, page;
    if (data == NULL || size == 0) {
        return 0;
    }
    first = (uintptr_t)data >> WRITE_PAGE_SHIFT;
    last = ((uintptr_t)data + (size - 1)) >> WRITE_PAGE_SHIFT;
    if (last - first >= WRITE_PAGES) {
        last = first + WRITE_PAGES - 1;
    }
    for (page = first; page <= last; page++) {
        if (handed_pages[page & (WRITE_PAGES - 1)] >= mark) {
            return 1;
        }
    }
    return 0;
}

int skies_gx_handed(const void *data, size_t size) { return handed_from(data, size, pending_mark); }

/* A mark for skies_gx_handed_from: what aurora may still read, or is handed from here on. */
unsigned int skies_gx_hand_mark(void) { return pending_mark; }

int skies_gx_handed_from(const void *data, size_t size, unsigned int mark) { return handed_from(data, size, mark); }

int skies_gx_handed_since_hold(const void *data, size_t size) { return handed_from(data, size, hold_mark); }

static void hand_bound_textures(void);
void skies_gx_hand_bound_arrays(void); /* src/sdk/gx_draw.c */

static void step_count(void) {
    drain_count++;
    if (drain_count == UINT32_MAX) {
        memset(handed_pages, 0, sizeof(handed_pages));
        drain_count = 1;
        pending_mark = 1;
    }
}

/* After a drain: nothing handed before it is read again unless still bound. */
void skies_gx_drained(void) {
    drains++;
    step_count();
    pending_mark = drain_count;
    hold_mark = UINT32_MAX;
    hand_bound_textures();
    skies_gx_hand_bound_arrays();
}

/* The number of drains so far: while it stands still, aurora may not have read what it was
 * handed (text.c reuses its glyph slots by it). */
unsigned int skies_gx_drains(void) { return drains; }

/* gx_draw.c starts holding commands back from aurora. */
void skies_gx_hold_began(void) {
    step_count();
    hold_mark = drain_count;
    hand_bound_textures();
    skies_gx_hand_bound_arrays();
}

/* Aurora has processed every command it was handed, but not the held ones. */
void skies_gx_published_drained(void) {
    if (hold_mark != UINT32_MAX) {
        pending_mark = hold_mark;
    }
}

/* A hash of the bytes, for the shadow check only. */
static u64 content_hash(const void *data, size_t size) {
    const unsigned char *bytes = data;
    u64 hash = 0xCBF29CE484222325ull ^ size;
    size_t i = 0;
    for (; i + 8 <= size; i += 8) {
        u64 word;
        memcpy(&word, bytes + i, sizeof(word));
        hash = (hash ^ word) * 0x100000001B3ull;
        hash ^= hash >> 29;
    }
    for (; i < size; i++) {
        hash = (hash ^ bytes[i]) * 0x100000001B3ull;
    }
    return hash;
}

typedef struct Identity {
    unsigned long long since; /* the write clock when it was made */
    u64 shadow;               /* the content hash, under SKIES_SHADOW=textures */
    u32 id;
    u32 version;
    u32 size;
    u32 used;
    union {
        TexKey tex;
        TlutKey tlut;
    } key;
} Identity;

typedef struct Identities {
    Identity *slots;
    u32 capacity;
    u32 used;
    size_t key_size;
} Identities;

static Identities tex_identities = {NULL, 0, 0, sizeof(TexKey)};
static Identities tlut_identities = {NULL, 0, 0, sizeof(TlutKey)};

enum { IDENTITY_UNKNOWN, IDENTITY_ON, IDENTITY_OFF };
static int identity_mode = IDENTITY_UNKNOWN;
static int identity_shadow;

static int identity_enabled(void) {
    if (identity_mode == IDENTITY_UNKNOWN) {
        const char *setting = getenv("SKIES_TEXTURE_IDENTITY");
        const char *shadow = getenv("SKIES_SHADOW");
        identity_mode = setting != NULL && strcmp(setting, "0") == 0 ? IDENTITY_OFF : IDENTITY_ON;
        identity_shadow = shadow != NULL && strstr(shadow, "textures") != NULL;
        if (identity_mode == IDENTITY_ON) {
            OSSetCacheRangeCallback(cache_range_written);
        }
    }
    return identity_mode == IDENTITY_ON;
}

static u64 key_hash(const void *key, size_t size) {
    const unsigned char *bytes = key;
    u64 hash = 0x9E3779B97F4A7C15ull;
    for (size_t i = 0; i < size; i += 4) {
        u32 word;
        memcpy(&word, bytes + i, sizeof(word));
        hash = (hash ^ word) * 0xFF51AFD7ED558CCDull;
        hash ^= hash >> 32;
    }
    return hash;
}

#define IDENTITIES_MAX (1u << 16)

static u32 identity_home(const Identities *table, const void *key) {
    return (u32)key_hash(key, table->key_size) & (table->capacity - 1);
}

/* The slot for `key`: its identity, or an unused slot to make one in. The table doubles at
 * half full up to IDENTITIES_MAX slots; past that it starts again empty, and the textures
 * in use are hashed once more. */
static Identity *identity_slot(Identities *table, const void *key) {
    u32 at;
    if (2 * (table->used + 1) > table->capacity) {
        Identities grown = *table;
        grown.capacity = table->capacity == 0 ? 4096 : table->capacity < IDENTITIES_MAX ? table->capacity * 2
                                                                                        : table->capacity;
        grown.used = 0;
        grown.slots = calloc(grown.capacity, sizeof(*grown.slots));
        if (grown.slots == NULL) {
            skies_log(SKIES_LOG_FATAL, "skies::gx", "out of memory for %u texture identities", grown.capacity);
            skies_exit(1);
        }
        if (grown.capacity != table->capacity) {
            for (u32 k = 0; k < table->capacity; k++) {
                if (table->slots[k].used) {
                    at = identity_home(&grown, &table->slots[k].key);
                    while (grown.slots[at].used) {
                        at = (at + 1) & (grown.capacity - 1);
                    }
                    grown.slots[at] = table->slots[k];
                    grown.used++;
                }
            }
        }
        free(table->slots);
        *table = grown;
    }
    at = identity_home(table, key);
    while (table->slots[at].used && memcmp(&table->slots[at].key, key, table->key_size) != 0) {
        at = (at + 1) & (table->capacity - 1);
    }
    return &table->slots[at];
}

/* The identity for an object of this key over [data, data + size): the earlier one when
 * nothing in the range was written since, else a new one made now. */
static Identity *identity_for(Identities *table, const void *key, const void *data, u32 size, u32 (*new_id)(void),
                              const char *what) {
    Identity *slot = identity_slot(table, key);
    if (slot->used && slot->size == size && unwritten_since(data, size, slot->since)) {
        if (identity_shadow && content_hash(data, size) != slot->shadow) {
            skies_log(SKIES_LOG_FATAL, "skies::gx",
                      "SKIES_SHADOW=textures: the %s at %p (0x%X bytes) changed with no write noted since its "
                      "identity was made",
                      what, data, size);
            abort();
        }
        return slot;
    }
    if (!slot->used) {
        table->used++;
    }
    memcpy(&slot->key, key, table->key_size);
    slot->used = 1;
    slot->size = size;
    slot->since = atomic_load_explicit(&write_clock, memory_order_relaxed);
    slot->id = new_id();
    slot->version = 1;
    slot->shadow = identity_shadow ? content_hash(data, size) : 0;
    return slot;
}

static u32 owners_hash(const void *game, u32 capacity) {
    return (u32)((((uintptr_t)game >> 2) * 0x9E3779B97F4A7C15ull) >> 32) & (capacity - 1);
}

static u32 *owners_slot(Owners *owners, const void *game) {
    u32 at;
    if (2 * (owners->used + 1) > owners->capacity) {
        Owners grown = {NULL, NULL, owners->capacity ? owners->capacity * 2 : 1024, owners->used};
        grown.address = calloc(grown.capacity, sizeof(*grown.address));
        grown.index = calloc(grown.capacity, sizeof(*grown.index));
        if (grown.address == NULL || grown.index == NULL) {
            skies_log(SKIES_LOG_FATAL, "skies::gx", "out of memory for %u object addresses", grown.capacity);
            skies_exit(1);
        }
        for (u32 k = 0; k < owners->capacity; k++) {
            if (owners->address[k] != NULL) {
                at = owners_hash(owners->address[k], grown.capacity);
                while (grown.address[at] != NULL) {
                    at = (at + 1) & (grown.capacity - 1);
                }
                grown.address[at] = owners->address[k];
                grown.index[at] = owners->index[k];
            }
        }
        free(owners->address);
        free(owners->index);
        *owners = grown;
    }
    at = owners_hash(game, owners->capacity);
    while (owners->address[at] != NULL && owners->address[at] != game) {
        at = (at + 1) & (owners->capacity - 1);
    }
    if (owners->address[at] == NULL) {
        owners->address[at] = game;
        owners->index[at] = UINT32_MAX;
        owners->used++;
    }
    return &owners->index[at];
}

/* A new entry for `game`, or, cleared, the one its address owned before. Reusing it
 * changes nothing a copy could still see that init with the tag intact would not:
 * that has always reused the entry. */
static u32 pool_entry_for(Pool *pool, Owners *owners, const void *game) {
    u32 *slot = owners_slot(owners, game);
    if (*slot < pool->count) {
        memset(pool_at(pool, *slot), 0, pool->size);
        return *slot;
    }
    *slot = pool_add(pool);
    return *slot;
}

/* The pool index tagged in the game's storage, or -1. */
static s64 tagged(const Pool *pool, const void *game, u32 tag) {
    u32 words[2];
    memcpy(words, game, sizeof(words));
    return words[0] == tag && words[1] < pool->count ? (s64)words[1] : -1;
}

static void tag(void *game, u32 tag_value, u32 index) {
    u32 words[2] = {tag_value, index};
    memcpy(game, words, sizeof(words));
}

/* The entry this storage owns, creating it (or taking over a copy) when needed. */
static TexEntry *tex_own(void *game) {
    s64 index = tagged(&tex_pool, game, TEX_TAG);
    TexEntry *entry;
    if (index >= 0 && ((TexEntry *)pool_at(&tex_pool, (u32)index))->owner == game) {
        return pool_at(&tex_pool, (u32)index);
    }
    {
        u32 fresh = pool_entry_for(&tex_pool, &tex_owners, game);
        entry = pool_at(&tex_pool, fresh);
        if (index >= 0 && (u32)index != fresh) {
            *entry = *(TexEntry *)pool_at(&tex_pool, (u32)index); /* a copy diverging from its original */
        }
        entry->owner = game;
        tag(game, TEX_TAG, fresh);
    }
    return entry;
}

static TexEntry *tex_find(const void *game) {
    s64 index = tagged(&tex_pool, game, TEX_TAG);
    if (index < 0) {
        skies_log(SKIES_LOG_ERROR, "skies::gx", "texture object %p was never initialized", game);
        return NULL;
    }
    return pool_at(&tex_pool, (u32)index);
}

static void default_lod(TexEntry *entry, u16 width, u16 height, GXBool mipmap) {
    u32 size = width > height ? width : height;
    int log2 = 0;
    while (size > 1) {
        size >>= 1;
        log2++;
    }
    entry->lod.min_filter = mipmap ? GX_LIN_MIP_LIN : GX_LINEAR;
    entry->lod.mag_filter = GX_LINEAR;
    entry->lod.min_lod = 0.0f;
    entry->lod.max_lod = mipmap ? (f32)log2 : 0.0f;
    entry->lod.lod_bias = 0.0f;
    entry->lod.bias_clamp = GX_FALSE;
    entry->lod.edge_lod = GX_TRUE;
    entry->lod.max_aniso = GX_ANISO_1;
}

/* The key of a texture object just initialised (TexKey). */
static void init_key(TexEntry *entry, const void *image, u16 width, u16 height, u32 format, GXTexWrapMode wrap_s,
                     GXTexWrapMode wrap_t, GXBool mipmap, u8 kind, u32 tlut) {
    memset(&entry->key, 0, sizeof(entry->key));
    entry->key.data = image;
    entry->key.format = format;
    entry->key.width = width;
    entry->key.height = height;
    entry->key.wrap_s = (u8)wrap_s;
    entry->key.wrap_t = (u8)wrap_t;
    entry->key.mipmap = (u8)mipmap;
    entry->key.kind = kind;
    entry->key.tlut = tlut;
}

/* GXInitTexObj */
void fn_8024FDD0(void *game, void *image, int width_wide, int height_wide, GXTexFmt format, GXTexWrapMode wrap_s,
                 GXTexWrapMode wrap_t, int mipmap_wide) {
    /* skies: narrowed on entry, as on PowerPC (decision 0013) */
    u16 width = (u16)width_wide; u16 height = (u16)height_wide; GXBool mipmap = (GXBool)(u8)mipmap_wide;
    TexEntry *entry = tex_own(game);
    GXInitTexObj(&entry->obj, image, width, height, format, wrap_s, wrap_t, mipmap);
    default_lod(entry, width, height, mipmap);
    init_key(entry, image, width, height, (u32)format, wrap_s, wrap_t, mipmap, 1, 0);
}

/* GXInitTexObjCI */
void fn_80250044(void *game, void *image, int width_wide, int height_wide, GXCITexFmt format, GXTexWrapMode wrap_s,
                 GXTexWrapMode wrap_t, int mipmap_wide, u32 tlut) {
    /* skies: narrowed on entry, as on PowerPC (decision 0013) */
    u16 width = (u16)width_wide; u16 height = (u16)height_wide; GXBool mipmap = (GXBool)(u8)mipmap_wide;
    TexEntry *entry = tex_own(game);
    GXInitTexObjCI(&entry->obj, image, width, height, format, wrap_s, wrap_t, mipmap, tlut);
    default_lod(entry, width, height, mipmap);
    init_key(entry, image, width, height, (u32)format, wrap_s, wrap_t, mipmap, 2, tlut);
}

/* GXInitTexObjLOD */
void fn_8025008C(void *game, GXTexFilter min_filter, GXTexFilter mag_filter, f32 min_lod, f32 max_lod, f32 lod_bias,
                 int bias_clamp_wide, int edge_lod_wide, GXAnisotropy max_aniso) {
    /* skies: narrowed on entry, as on PowerPC (decision 0013) */
    GXBool bias_clamp = (GXBool)(u8)bias_clamp_wide; GXBool edge_lod = (GXBool)(u8)edge_lod_wide;
    TexEntry *entry;
    if (tagged(&tex_pool, game, TEX_TAG) < 0) {
        skies_log(SKIES_LOG_ERROR, "skies::gx", "GXInitTexObjLOD on uninitialized texture object %p", game);
        return;
    }
    entry = tex_own(game);
    GXInitTexObjLOD(&entry->obj, min_filter, mag_filter, min_lod, max_lod, lod_bias, bias_clamp, edge_lod, max_aniso);
    entry->key.lod_set = 1;
    entry->key.min_filter = (u32)min_filter;
    entry->key.mag_filter = (u32)mag_filter;
    memcpy(&entry->key.min_lod_bits, &min_lod, sizeof(u32));
    memcpy(&entry->key.max_lod_bits, &max_lod, sizeof(u32));
    memcpy(&entry->key.lod_bias_bits, &lod_bias, sizeof(u32));
    entry->key.bias_clamp = bias_clamp;
    entry->key.edge_lod = edge_lod;
    entry->key.max_aniso = (u32)max_aniso;
    /* The SDK stores these in register fields; read back as it would. */
    entry->lod.min_filter = min_filter;
    entry->lod.mag_filter = mag_filter;
    entry->lod.min_lod = (f32)(u8)(16.0f * (min_lod < 0.0f ? 0.0f : min_lod > 10.0f ? 10.0f : min_lod)) / 16.0f;
    entry->lod.max_lod = (f32)(u8)(16.0f * (max_lod < 0.0f ? 0.0f : max_lod > 10.0f ? 10.0f : max_lod)) / 16.0f;
    entry->lod.lod_bias = (f32)(s8)(32.0f * (lod_bias < -4.0f ? -4.0f : lod_bias > 3.99f ? 3.99f : lod_bias)) /
                          32.0f;
    entry->lod.bias_clamp = bias_clamp;
    entry->lod.edge_lod = edge_lod;
    entry->lod.max_aniso = max_aniso;
}

/* GXGetTexObjLODAll */
void fn_80250228(const void *game, GXTexFilter *min_filter, GXTexFilter *mag_filter, f32 *min_lod, f32 *max_lod,
                 f32 *lod_bias, GXBool *bias_clamp, GXBool *edge_lod, GXAnisotropy *max_aniso) {
    TexEntry *entry = tex_find(game);
    TexLod lod = {GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE, GX_ANISO_1};
    if (entry != NULL) {
        lod = entry->lod;
    }
    *min_filter = lod.min_filter;
    *mag_filter = lod.mag_filter;
    *min_lod = lod.min_lod;
    *max_lod = lod.max_lod;
    *lod_bias = lod.lod_bias;
    *bias_clamp = lod.bias_clamp;
    *edge_lod = lod.edge_lod;
    *max_aniso = lod.max_aniso;
}

typedef struct CopyMark {
    void *dest;
    u32 serial;
    u32 drawn; /* the frame count (skies_vi_frames) at its last GXLoadTexObj */
} CopyMark;

int skies_gx_copy_short(void *dest, GXBool clear);

static CopyMark copies[MAX_COPIES];
static u32 copy_serial;

/* GXCopyTex */
void fn_8024F2F0(void *dest, int clear_wide) {
    GXBool clear = (GXBool)(u8)clear_wide; /* skies: narrowed on entry, as on PowerPC (decision 0013) */
    u32 words[2];
    int slot = -1;
    GXEnd(); /* src/sdk/gx_draw.c */
    if (!skies_gx_copy_short(dest, clear)) { /* src/sdk/gx_copy.cpp */
        GXCopyTex(dest, clear);
    }
    for (int i = 0; i < MAX_COPIES; i++) {
        if (copies[i].dest == dest || (slot < 0 && copies[i].dest == NULL)) {
            slot = i;
            if (copies[i].dest == dest) {
                break;
            }
        }
    }
    if (slot < 0) {
        slot = (int)(copy_serial % MAX_COPIES); /* forget the oldest-numbered slot */
    }
    copies[slot].dest = dest;
    copies[slot].serial = ++copy_serial;
    copies[slot].drawn = ~0u;
    words[0] = COPY_TAG;
    words[1] = copies[slot].serial;
    memcpy(dest, words, sizeof(words));
    skies_gx_memory_written(dest, sizeof(words));
}

/* Drops aurora's copy at `data` when the memory no longer holds the copy's signature. */
static void check_copy(const void *data) {
    for (int i = 0; i < MAX_COPIES; i++) {
        if (copies[i].dest == data && data != NULL) {
            u32 words[2];
            memcpy(words, data, sizeof(words));
            if (words[0] != COPY_TAG || words[1] != copies[i].serial) {
                GXDestroyCopyTex(copies[i].dest);
                copies[i].dest = NULL;
            }
            copies[i].drawn = skies_vi_frames();
            return;
        }
    }
}

/* Whether this tick has loaded the copy at `dest` as a texture since it was last copied
 * (src/sdk/gx_copy.cpp): a copy made there now feeds the picture back into itself. */
int skies_gx_copy_drawn(const void *dest) {
    for (int i = 0; i < MAX_COPIES; i++) {
        if (copies[i].dest == dest && dest != NULL) {
            return copies[i].drawn == skies_vi_frames();
        }
    }
    return 0;
}

/* The texture objects last loaded into each map, for the wide-art check (gx_draw.c). */
static GXTexObj loaded[GX_MAX_TEXMAP];
static bool loaded_valid[GX_MAX_TEXMAP];

const GXTexObj *skies_gx_texture(GXTexMapID id) {
    return id < GX_MAX_TEXMAP && loaded_valid[id] ? &loaded[id] : NULL;
}

/* The TLUTs last loaded into each slot (aurora has 20; the SDK's IDs go to 19). */
static TlutKey loaded_tluts[32];
static GXTlutObj loaded_tlut_objects[32];

/* What texture map 0 holds, for the scene path (src/features/graphics/scene.c): the texture
 * object, and for a paletted one its slot and the TLUT in it, since images with their own
 * palettes share a slot. Compared byte by byte there, so it is cleared before it is filled. */
typedef struct BoundTexture {
    u32 valid;
    u32 tlut_slot; /* 32: not paletted */
    TlutKey tlut;
    GXTlutObj tlut_object;
    GXTexObj object;
} BoundTexture;
_Static_assert(sizeof(BoundTexture) <= SKIES_GX_BOUND_TEXTURE_BYTES, "SKIES_GX_BOUND_TEXTURE_BYTES holds BoundTexture");
static union {
    BoundTexture texture;
    u8 bytes[SKIES_GX_BOUND_TEXTURE_BYTES];
} bound;

/*
 * skies_gx_bound_texture (port; the scene path): what texture map 0 holds.
 *
 * In: none.
 * Out: SKIES_GX_BOUND_TEXTURE_BYTES bytes, to be copied, compared and given back to
 *   skies_gx_bind_texture; they mean nothing else to the caller.
 * Side effects: none.
 */
const void *skies_gx_bound_texture(void) { return &bound; }

/*
 * skies_gx_bind_texture (port; the scene path): loads texture map 0 as it was.
 *
 * In: bytes copied from skies_gx_bound_texture.
 * Out: none.
 * Side effects: loads the TLUT into its slot when that slot holds another, then the texture
 *   object. A copied frame's mark (skies_gx_copy_drawn) is left alone: the game's own load of
 *   it made it. Nothing when no texture had been loaded.
 */
void skies_gx_bind_texture(const void *value) {
    BoundTexture texture;
    memcpy(&texture, value, sizeof(texture));
    if (texture.valid == 0) {
        return;
    }
    GXEnd(); /* src/sdk/gx_draw.c */
    if (texture.tlut_slot < 32 && memcmp(&loaded_tlut_objects[texture.tlut_slot], &texture.tlut_object,
                                         sizeof(texture.tlut_object)) != 0) {
        skies_gx_hand(texture.tlut.data, texture.tlut.entries * 2u);
        GXLoadTlut(&texture.tlut_object, texture.tlut_slot);
        loaded_tluts[texture.tlut_slot] = texture.tlut;
        loaded_tlut_objects[texture.tlut_slot] = texture.tlut_object;
    }
    skies_gx_hand(GXGetTexObjData(&texture.object), GXGetTexObjSourceSize(&texture.object));
    GXLoadTexObj(&texture.object, GX_TEXMAP0);
    loaded[GX_TEXMAP0] = texture.object;
    loaded_valid[GX_TEXMAP0] = true;
    memcpy(&bound, value, sizeof(bound));
}

static void hand_bound_textures(void) {
    for (int i = 0; i < GX_MAX_TEXMAP; i++) {
        if (loaded_valid[i]) {
            skies_gx_hand(GXGetTexObjData(&loaded[i]), GXGetTexObjSourceSize(&loaded[i]));
        }
    }
    for (int i = 0; i < 32; i++) {
        skies_gx_hand(loaded_tluts[i].data, loaded_tluts[i].entries * 2u);
    }
}

/* GXLoadTexObj */
void fn_802504A4(const void *game, GXTexMapID id) {
    TexEntry *entry;
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* a pose needs only its vertices (scene_hooks.h) */
    }
    entry = tex_find(game);
    GXEnd(); /* src/sdk/gx_draw.c */
    if (entry != NULL) {
        const void *data = GXGetTexObjData(&entry->obj);
        check_copy(data);
        if (data != NULL) {
            skies_gx_hand(data, GXGetTexObjSourceSize(&entry->obj));
        }
        if (data != NULL && entry->key.kind != 0 && identity_enabled()) {
            u32 size = GXGetTexObjSourceSize(&entry->obj);
            if (size != 0) {
                Identity *identity = identity_for(&tex_identities, &entry->key, data, size, GXNewTexObjId, "texture");
                GXSetTexObjIdentity(&entry->obj, identity->id, identity->version);
            }
        }
        GXLoadTexObj(&entry->obj, id);
        if (id < GX_MAX_TEXMAP) {
            loaded[id] = entry->obj; /* a copy: the pool may move */
            loaded_valid[id] = true;
        }
        if (id == GX_TEXMAP0) {
            const u32 slot = entry->key.kind == 2 && entry->key.tlut < 32 ? entry->key.tlut : 32;
            memset(&bound, 0, sizeof(bound));
            bound.texture.valid = 1;
            bound.texture.tlut_slot = slot;
            bound.texture.object = entry->obj;
            if (slot < 32) {
                bound.texture.tlut = loaded_tluts[slot];
                bound.texture.tlut_object = loaded_tlut_objects[slot];
            }
        }
    }
}

/* GXInitTlutObj */
void fn_802504F8(void *game, void *lut, GXTlutFmt format, int entries_wide) {
    u16 entries = (u16)entries_wide; /* skies: narrowed on entry, as on PowerPC (decision 0013) */
    s64 index = tagged(&tlut_pool, game, TLUT_TAG);
    TlutEntry *entry;
    if (index < 0 || ((TlutEntry *)pool_at(&tlut_pool, (u32)index))->owner != game) {
        index = pool_entry_for(&tlut_pool, &tlut_owners, game);
        tag(game, TLUT_TAG, (u32)index);
    }
    entry = pool_at(&tlut_pool, (u32)index);
    entry->owner = game;
    GXInitTlutObj(&entry->obj, lut, format, entries);
    entry->key.data = lut;
    entry->key.format = (u32)format;
    entry->key.entries = entries;
}

/* GXLoadTlut */
void fn_80250540(const void *game, u32 tlut) {
    s64 index = tagged(&tlut_pool, game, TLUT_TAG);
    GXEnd(); /* src/sdk/gx_draw.c */
    if (index < 0) {
        skies_log(SKIES_LOG_ERROR, "skies::gx", "TLUT object %p was never initialized", game);
        return;
    }
    {
        TlutEntry *entry = pool_at(&tlut_pool, (u32)index);
        skies_gx_hand(entry->key.data, entry->key.entries * 2u);
        if (tlut < 32) {
            loaded_tluts[tlut] = entry->key;
        }
        if (entry->key.data != NULL && entry->key.entries != 0 && identity_enabled()) {
            Identity *identity = identity_for(&tlut_identities, &entry->key, entry->key.data, entry->key.entries * 2u,
                                              GXNewTlutObjId, "TLUT");
            GXSetTlutObjIdentity(&entry->obj, identity->id, identity->version);
        }
        GXLoadTlut(&entry->obj, tlut);
        if (tlut < 32) {
            loaded_tlut_objects[tlut] = entry->obj;
            if (bound.texture.valid != 0 && bound.texture.tlut_slot == tlut) {
                bound.texture.tlut = entry->key;
                bound.texture.tlut_object = entry->obj;
            }
        }
    }
}

/*
 * TMEM regions. Aurora uploads textures and palettes to the GPU itself and has no
 * TMEM to divide, so the game's region setup (render_setup_for_screen_size) is accepted and ignored.
 */

/* GXInitTlutRegion */
void GXInitTlutRegion(void *region, u32 tmem_address, u32 size) {
    (void)region;
    (void)tmem_address;
    (void)size;
}

/* GXSetTlutRegionCallback: returns the previous callback, as the SDK does. */
void *fn_802508AC(void *callback) {
    static void *current;
    void *previous = current;
    current = callback;
    return previous;
}

/* GXInvalidateTexRegion */
void fn_80250744(const void *region) { (void)region; }

/*
 * GXSetArray. Aurora's form also takes the array's size, because it copies the
 * array to the GPU, and its byte order. The SDK form has neither, so the size is
 * bounded by what an index can reach (16-bit indices, 65,536 entries) and by the end
 * of the memory the array lies in, so the copy never reads past it. Arrays in the
 * retail image are in host byte order (the loader swapped them); everything else is
 * disc data, which stays big-endian (plan section 3). Game code that builds arrays
 * in host order, or draws data a converter swapped, calls skies_gx_set_host_array.
 */
extern char *skies_heap_arena_lo;
extern char *skies_heap_arena_hi;
extern unsigned char skies_retail_image[];
extern const u32 skies_retail_image_size;

static void set_array(GXAttr attr, const void *base, u8 stride, bool little_endian) {
    const char *p = base;
    u32 size = 0x10000u * (stride ? stride : 1);

    if (p >= (const char *)skies_retail_image && p < (const char *)skies_retail_image + skies_retail_image_size) {
        u32 left = (u32)((const char *)skies_retail_image + skies_retail_image_size - p);
        size = size < left ? size : left;
        little_endian = true;
    } else if (skies_heap_arena_lo != NULL && p >= skies_heap_arena_lo && p < skies_heap_arena_hi) {
        u32 left = (u32)(skies_heap_arena_hi - p);
        size = size < left ? size : left;
    } else if (p != NULL) {
        static int warned;
        if (!warned) {
            warned = 1;
            skies_log(SKIES_LOG_WARNING, "skies::gx", "GXSetArray(%d, %p): array outside the game heap and data", attr,
                      base);
        }
    }
    skies_gx_array(attr, base, size, stride, little_endian); /* set when a primitive uses it (gx_draw.c) */
}

int skies_gx_join_array(GXAttr attr, const void *base, u8 stride); /* gx_draw.c: a run of strips may go on */
void skies_gx_join_forget(void);

/*
 * fn_8024DA00: GXSetArray, the SDK form the game calls by address.
 *
 * Game: points the GPU at a vertex attribute array (positions, normals, colours, texture
 *   coordinates) for every indexed draw.
 * In: the attribute; the array's address; the stride (taken as int, narrowed to u8).
 * Out: nothing.
 * Side effects: hands aurora the array with a size bounded by 65,536 entries and by the end of
 *   the memory it lies in (the retail image, read in host order, or the game heap, read
 *   big-endian); logs once for an array outside both.
 * Confirmed: read from code; the size the SDK form lacks is the contract in
 *   the development notes (section 4, "GXSetArray needs a size").
 */
void fn_8024DA00(GXAttr attr, const void *base, int stride_wide) {
    if (skies_gx_join_array(attr, base, (u8)stride_wide)) {
        return;
    }
    set_array(attr, base, (u8)stride_wide, false); /* skies: narrowed on entry, as on PowerPC (decision 0013) */
}

/* For a run of strips (gx_draw.c): the array it held, or the run's own. */
void skies_gx_join_set(const void *base, u8 stride) { set_array(GX_VA_TEX0, base, stride, false); }

/* GXSetArray for game data a load-boundary converter put in host byte order (model
 * vertex lists, src/formats/model_data.c), which overrides pass here instead. */
void skies_gx_set_host_array(GXAttr attr, const void *base, u8 stride) {
    if (attr == GX_VA_TEX0) {
        skies_gx_join_forget();
    }
    set_array(attr, base, stride, true);
}

/*
 * GXSetBlendMode. Aurora implements three logic ops (clear, copy, no-op). The game's
 * full-screen shadow passes (screen_filter_clear_and_copy, screen_filter_draw_two_copies) also combine with OR and AND,
 * source and destination factors one, over colours that are 0 or full. On such values
 * OR is a saturating add and AND a product, so those two become blends; any other op
 * aurora lacks is drawn as a copy and logged once. With --real-clouds, the clouds are
 * told whether the mode blends (skies_real_clouds_blend_mode, src/features/graphics/real_clouds.cpp).
 */
void fn_80251A58(GXBlendMode mode, GXBlendFactor source, GXBlendFactor destination, GXLogicOp op) {
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* a pose needs only its vertices (scene_hooks.h) */
    }
    GXEnd(); /* src/sdk/gx_draw.c */
    skies_scene_note_blend((int)mode, (int)source, (int)destination, (int)op); /* the scene path (scene.c) */
    skies_bloom_note_blend(mode, source, destination, skies_cel_shade_perspective()); /* SKIES_BLOOM_SURVEY */
    if (skies_real_clouds_enabled()) {
        skies_real_clouds_blend_mode((int)mode); /* which 3D draws blend */
    }
    if (mode == GX_BM_LOGIC) {
        switch (op) {
        case GX_LO_CLEAR:
        case GX_LO_COPY:
        case GX_LO_NOOP:
            break;
        case GX_LO_OR:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_COPY);
            return;
        case GX_LO_AND:
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_SRCCLR, GX_LO_COPY);
            return;
        default: {
            static int warned;
            if (!warned) {
                warned = 1;
                skies_log(SKIES_LOG_WARNING, "skies::gx", "logic op %d drawn as a copy", (int)op);
            }
            op = GX_LO_COPY;
            break;
        }
        }
    }
    GXSetBlendMode(mode, source, destination, op);
}

/* Save states (src/features/savestate): the texture objects, by the storage that owns them,
 * and what is loaded and copied. */
static void state_pool(SkiesState *state, Pool *pool, Owners *owners, const char *name) {
    u32 count = pool->count;
    u32 i;
    skies_state_local(state, "count", &count, sizeof(count));
    if (skies_state_loading(state)) {
        pool->count = 0;
        while (pool->count < count) {
            pool_add(pool);
        }
        free(owners->address);
        free(owners->index);
        memset(owners, 0, sizeof(*owners));
    }
    skies_state_bytes(state, name, pool->entries, (size_t)count * pool->size);
    if (skies_state_loading(state)) {
        for (i = 0; i < count; i++) {
            const void *owner = skies_state_pointer(state, *(const void **)pool_at(pool, i)); /* its first field */
            if (owner != NULL) {
                *owners_slot(owners, owner) = i;
            }
        }
    }
}

void skies_state_gx_objects(SkiesState *state) {
    state_pool(state, &tex_pool, &tex_owners, "texture objects");
    state_pool(state, &tlut_pool, &tlut_owners, "TLUT objects");
    SKIES_STATE_VALUE(state, copies);
    SKIES_STATE_VALUE(state, copy_serial);
    SKIES_STATE_VALUE(state, loaded);
    SKIES_STATE_VALUE(state, loaded_valid);
    SKIES_STATE_VALUE(state, loaded_tluts);
    SKIES_STATE_VALUE(state, loaded_tlut_objects);
    SKIES_STATE_VALUE(state, bound);
}
