/*
 * Primitive and display list adapters.
 *
 * In the SDK the game was built against, GXEnd is an empty inline, so the game never
 * calls it: a primitive ends when its last vertex is written. Aurora's GXBegin
 * requires a GXEnd for the previous primitive, which closes the draw in its command
 * stream. So the port ends the open primitive at the first GX call that is not
 * vertex data: here before a primitive begins, a display list is recorded or called
 * and a recording ends; in every generated GX wrapper (tools/port/bridge.py) and the
 * object adapters that load state (gx_objects.c); and at the frame boundary
 * (VIWaitForRetrace). Game code may write vertices straight to the FIFO
 * (skies_fifo_*), which leaves the primitive open, as on the console. Bridge code
 * calls GXEnd through bridge.h, which makes it skies_gx_end.
 *
 * The game records display lists into its own render arena (display_list_open_recording,
 * display_list_open_first_recording) and replays them, and those from disc models, with GXCallDisplayList.
 * Aurora records into the game's buffer in the same big-endian command format, with
 * its own commands for host-only state (array and texture pointers), so a host list
 * can be longer than the console's. Aurora drops what does not fit; the adapter
 * reports a recording that filled its buffer.
 *
 * Indexed vertex arrays. The SDK's GXSetArray has no size, and aurora uploads an
 * array, from its base up to the size it is given, at the first draw after it is set.
 * The game points arrays at CPU-built render buffers and at each strip of a model
 * (a texture coordinate array per strip), so a size bounded only by what a 16-bit
 * index can reach would upload hundreds of kilobytes per strip and overflow aurora's
 * per-frame storage. So the bridge holds a primitive's vertex data until it closes,
 * reads the indices each indexed attribute uses (from the vertex descriptor and
 * attribute formats it tracks), and only then sets the arrays, each to the size its
 * indices reach (growing it when a later primitive reaches further), followed by the
 * primitive. An array still pending when a display list is called is set to its
 * bound, and a recording forgets which arrays aurora has, since a display list
 * records array loads without applying them.
 */

#include "bridge.h"
#include "platform.h"

#include <dolphin/gx/GXAurora.h>
#include "../features/savestate/save_state.h"
#include <stdint.h>
#include <xxhash.h>

#undef GXEnd
#undef GXSetVtxDesc
#undef GXClearVtxDesc
#undef GXSetVtxAttrFmt

static u32 recording_size;
static bool recording;

/* The vertex descriptor and attribute formats, as the game set them through the SDK. */
static u8 descriptor[GX_VA_MAX_ATTR];
static struct {
    u8 count;
    u8 type;
    u8 frac;
} formats[GX_MAX_VTXFMT][GX_VA_MAX_ATTR];

typedef struct {
    const void *base;
    u32 bound; /* what the base's memory allows (gx_objects.c) */
    u32 set;   /* the size aurora has, 0 while the array is pending */
    u8 stride;
    bool little_endian;
    bool valid;
    bool snapshot_late; /* the copy is filled at the next drain */
    const u8 *snapshot; /* the copy aurora has instead (snapshot_array), or NULL */
    u32 snapshot_size;
    u32 snapshot_window; /* the drain window the copy was taken in */
} Array;
static Array arrays[GX_VA_MAX_ATTR];

/*
 * When aurora reads the game's memory. Aurora's FIFO processor reads an array (and a
 * texture) when it reaches the draw, at a moment that depends on thread timing, and the
 * game rewrites some arrays between draws in the same frame: the hideout's torches share
 * one 24-byte texture coordinate array, rewritten before each torch's draw (found by
 * --trace-gx's draw hash on 2026-12-15), and the s37 Moon Stone Cannon steps a 108-byte
 * array of scrolling texture coordinates between display lists it records and calls. The
 * console's GPU runs behind the CPU and reads them after the last rewrite, so every torch
 * shows the same flame picture (Dolphin, single-core, shows the same).
 *
 * By default (SKIES_ARRAY_READ=drain) the frame's first draw holds the commands back from
 * aurora (GXAuroraHoldPublish) until the next drain the console has too, the frame's end
 * or GXDrawDone, and aurora reads everything in place then, while the game waits. A wait
 * before a free is the port's, not the console's: it waits only for the commands aurora
 * already has, unless the block was handed to the held ones (src/sdk/gx_sync.cpp). The
 * cost is the decoder's overlap with the game's frame (docs/perf.md).
 *
 * SKIES_ARRAY_READ=learned keeps the overlap. A primitive whose indices reach at most
 * SNAPSHOT_MAX bytes of an array hands aurora a copy of them, taken at the draw, unless the
 * array is one the game rewrites after a draw has used it ("late"): its copy is filled at
 * the next frame end or GXDrawDone, and the commands are held until then. An array is found
 * to be late at a drain, when its live bytes no longer match a copy taken at a draw since
 * the last drain; from then on its copies are filled at drains. The other arrays aurora
 * reads in place (set to their bound before a display list, or over SNAPSHOT_MAX) are
 * hashed when set and again at the drain, and one that changed is late too, copied at
 * drains up to LATE_COPY_MAX bytes. A block heap_free is about to free drops the copies
 * that would compare against it, and fills the late copies of it first
 * (skies_gx_arrays_freeing). The first frame an array is rewritten can still draw by where
 * frees land (s37 frame 43866), which is why it is not the default. SKIES_ARRAY_READ=draw
 * copies every small array at its draw, which is wrong for the torches. Copies live in
 * per-frame chunks, reused SNAPSHOT_FRAMES frames later, long after the frame-end drain
 * (and --fps's replays) have read them. Display lists being recorded keep the game's
 * pointers: they are drawn again in later frames.
 */
#define SNAPSHOT_MAX 512
#define LATE_COPY_MAX (64 * 1024)
#define SNAPSHOT_FRAMES 4
#define SNAPSHOT_CHUNK (64 * 1024)

typedef struct SnapshotChunk {
    struct SnapshotChunk *next;
    u32 used;
    u8 bytes[SNAPSHOT_CHUNK];
} SnapshotChunk;

static SnapshotChunk *snapshot_frames[SNAPSHOT_FRAMES]; /* each frame's chunks, newest first */
static u32 snapshot_frame = UINT32_MAX;

static u8 *snapshot_alloc(u32 size) {
    u32 frame = skies_vi_frames();
    u32 bucket = frame % SNAPSHOT_FRAMES;
    SnapshotChunk *chunk;
    size = (size + 31u) & ~31u;
    if (frame != snapshot_frame) {
        /* This bucket last held the frame SNAPSHOT_FRAMES ago: reuse its chunks. */
        snapshot_frame = frame;
        for (chunk = snapshot_frames[bucket]; chunk != NULL; chunk = chunk->next) {
            chunk->used = 0;
        }
    }
    for (chunk = snapshot_frames[bucket]; chunk != NULL; chunk = chunk->next) {
        if (SNAPSHOT_CHUNK - chunk->used >= size) {
            break;
        }
    }
    if (chunk == NULL) {
        chunk = malloc(sizeof(*chunk));
        if (chunk == NULL) {
            skies_log(SKIES_LOG_FATAL, "skies::gx", "out of memory for array copies");
            skies_exit(1);
        }
        chunk->used = 0;
        chunk->next = snapshot_frames[bucket];
        snapshot_frames[bucket] = chunk;
    }
    chunk->used += size;
    return chunk->bytes + chunk->used - size;
}

/* Each vertex format's layout under the current descriptor: where each attribute starts
 * in a vertex (up to GX_VA_TEX7), how many indices it holds, and the vertex's size. Worked
 * out when a primitive first needs it and kept until the descriptor or that format's
 * attributes change (skies_gx_set_vtx_desc, skies_gx_clear_vtx_desc,
 * skies_gx_set_vtx_attr_fmt). */
typedef struct {
    bool valid;
    u32 size;
    u32 offsets[GX_VA_MAX_ATTR];
    u32 counts[GX_VA_MAX_ATTR];
} Layout;
static Layout layouts[GX_MAX_VTXFMT];

static void forget_layouts(void) {
    for (int format = 0; format < GX_MAX_VTXFMT; format++) {
        layouts[format].valid = false;
    }
}

static struct {
    bool open;
    GXPrimitive primitive;
    GXVtxFmt format;
    u16 vertices;
    u8 *data;   /* the vertex bytes, in the FIFO's big-endian order */
    u32 length; /* once closed; while open, the game's stores move skies_fifo_next */
    u32 capacity;
    bool posed; /* begun while an item is drawn posed half way (skies_scene_posing): only its shape and positions count */
} pending;

/* A run of a model's strips, made into one (join_*, below): the strips already in it, and the texture
 * coordinates the open one indexes. */
static struct {
    u8 *data;         /* their vertices, the indices counted in halfwords from `first` */
    u32 length;
    u32 capacity;
    u32 vertices;
    u32 strips;
    const u8 *first;    /* the first strip's texture coordinates, which tell the run from others; NULL without any */
    u32 highest;        /* the highest index of the run */
    const u8 *base;     /* the open strip's, from the last GXSetArray */
    const u8 *next;     /* a GXSetArray since the open strip, held until the next call tells whether the run goes on */
} joined;
static u8 join_stride; /* of joined.base */
void skies_gx_join_set(const void *base, u8 stride); /* src/sdk/gx_objects.c: the GXSetArray itself */

/* The open primitive's next byte and the end of its buffer; NULL when none is open
 * (src/prelude/skies_prelude.h: the game's stores write through them inline). */
unsigned char *skies_fifo_next;
unsigned char *skies_fifo_end;

static GXAttr slot(GXAttr attr) { return attr == GX_VA_NBT ? GX_VA_NRM : attr; }

void skies_gx_set_vtx_desc(GXAttr attr, GXAttrType type) {
    skies_gx_end();
    forget_layouts();
    if ((u32)slot(attr) < GX_VA_MAX_ATTR) {
        descriptor[slot(attr)] = (u8)type;
    }
    GXSetVtxDesc(attr, type);
}

void skies_gx_clear_vtx_desc(void) {
    skies_gx_end();
    forget_layouts();
    memset(descriptor, 0, sizeof(descriptor));
    GXClearVtxDesc();
}

void skies_gx_set_vtx_attr_fmt(GXVtxFmt format, GXAttr attr, GXCompCnt count, GXCompType type, u8 frac) {
    skies_gx_end();
    if ((u32)format < GX_MAX_VTXFMT) {
        layouts[format].valid = false;
    }
    if ((u32)format < GX_MAX_VTXFMT && (u32)slot(attr) < GX_VA_MAX_ATTR) {
        formats[format][slot(attr)].count = (u8)count;
        formats[format][slot(attr)].type = (u8)type;
        formats[format][slot(attr)].frac = frac;
    }
    GXSetVtxAttrFmt(format, attr, count, type, frac);
}

void skies_gx_array(GXAttr attr, const void *base, u32 bound, u8 stride, bool little_endian) {
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return; /* a pose's primitives have none (close_primitive) */
    }
    skies_gx_end();
    attr = slot(attr);
    if ((u32)attr >= GX_VA_MAX_ATTR) {
        return;
    }
    arrays[attr] = (Array){.base = base, .bound = bound, .stride = stride, .little_endian = little_endian,
                           .valid = true};
}

/* The copies taken since the last drain, which the drain fills (late) or checks. */
typedef struct {
    const u8 *base; /* NULL once its block is freed */
    u8 *copy;       /* NULL for an array aurora reads in place, checked by its hash */
    u32 size;
    bool late;
    u64 hash;
} WindowCopy;
static WindowCopy *window;
static u32 window_count;
static u32 window_capacity;
static uintptr_t window_lo = UINTPTR_MAX; /* the bases' extent, for skies_gx_arrays_freeing */
static uintptr_t window_hi;
static u32 window_number;
static bool holding;    /* aurora is handed no commands until the next drain */
static bool free_drain; /* the drain under way is heap_free's, not a frame's end or GXDrawDone */

int skies_gx_holding(void) { return holding; }

void skies_gx_free_drain(int active) { free_drain = active != 0; }

enum { ARRAY_READ_UNKNOWN, ARRAY_READ_LEARNED, ARRAY_READ_DRAIN, ARRAY_READ_DRAW };
static int array_read;

void skies_gx_drain(void); /* src/sdk/gx_sync.cpp */

static bool along; /* aurora reads while the scene is drawn (skies_gx_read_along) */

static void hold_now(void) {
    if (!holding) {
        holding = true;
        skies_gx_hold_began(); /* src/sdk/gx_objects.c */
        GXAuroraHoldPublish(GX_TRUE);
    }
}

static void hold(void) {
    if (!along) {
        hold_now();
    }
}

int skies_gx_reading_along(void) { return along && !holding; }

static u32 primitives_begun;

/* The primitives the game has begun so far, for the scene path to tell a busy tick by. */
unsigned int skies_gx_primitives(void) { return primitives_begun; }

/* What is written while aurora reads along (skies_gx_read_along): in order and apart, once it does. */
typedef struct {
    uintptr_t begin, end;
} Unsettled;
static Unsettled *unsettled;
static u32 unsettled_count;
static u32 unsettled_capacity;

/* Whether any of it lies in a range. */
static bool is_unsettled(const void *data, size_t size) {
    const uintptr_t begin = (uintptr_t)data;
    u32 low = 0, high = unsettled_count;
    while (low < high) { /* the first that ends after the range begins */
        const u32 middle = (low + high) / 2;
        if (unsettled[middle].end > begin) {
            high = middle;
        } else {
            low = middle + 1;
        }
    }
    return low < unsettled_count && unsettled[low].begin < begin + size;
}

static int compare_unsettled(const void *a, const void *b) {
    const uintptr_t first = ((const Unsettled *)a)->begin, second = ((const Unsettled *)b)->begin;
    return (first > second) - (first < second);
}

static void settle_order(void) {
    u32 kept = 0;
    qsort(unsettled, unsettled_count, sizeof(*unsettled), compare_unsettled);
    for (u32 i = 0; i < unsettled_count; i++) {
        if (kept != 0 && unsettled[i].begin <= unsettled[kept - 1].end) {
            if (unsettled[i].end > unsettled[kept - 1].end) {
                unsettled[kept - 1].end = unsettled[i].end;
            }
        } else {
            unsettled[kept++] = unsettled[i];
        }
    }
    unsettled_count = kept;
}

/* Said before skies_gx_read_along(1): these bytes are written while the draws are made, and a draw that has aurora read them
 * is to see them as the last write leaves them. */
void skies_gx_read_along_but(const void *data, size_t size) {
    if (unsettled_count == unsettled_capacity) {
        const u32 capacity = unsettled_capacity ? unsettled_capacity * 2 : 256;
        Unsettled *grown = realloc(unsettled, capacity * sizeof(*grown));
        if (grown == NULL) {
            skies_log(SKIES_LOG_FATAL, "skies::gx", "out of memory for what is written while aurora reads");
            skies_exit(1);
        }
        unsettled = grown;
        unsettled_capacity = capacity;
    }
    unsettled[unsettled_count++] = (Unsettled){.begin = (uintptr_t)data, .end = (uintptr_t)data + size};
}

/* A frame aurora reads while the game runs the next (src/host/vi.c, aurora_end_frame_deferred):
 * the next frame's commands are held from its start, so a free of a block handed to them
 * drains them all, and one handed only to the frame aurora is reading waits for that alone
 * (src/sdk/gx_sync.cpp). */
void skies_gx_hold_frame(void) { hold(); }

/*
 * skies_gx_read_along (port; the scene path's flush, src/features/graphics/scene.c).
 * Game: none; while a tick's recorded draws are made, once its tasks are done.
 * In: 1 before the draws, 0 after them.
 * Out: 1 when aurora reads along, else 0: the draws are held as ever.
 * Side effects: the first waits for what was held until then. Between the two aurora decodes the commands as they are
 *   written, on its own thread; the second waits for what is left. The commands are held for the sake of what the game
 *   rewrites after a draw (above), and its tasks have done that by now. But the scene takes their writes to models back and
 *   does each again before the draws that came after it: it names those first (skies_gx_read_along_but), and from the
 *   first draw that has aurora read any of them the commands are held once more, until the next drain.
 *   SKIES_SHADOW=rewrites says of a range that changed whether aurora was reading. SKIES_READ_ALONG=0 holds them all.
 * Confirmed: without the holding, 1,604 ranges changed at the tornadoes while aurora read, and 1 at Sailors' Island,
 *   with the same pictures (Mac, 2027-01-01, cc28c0be). With it pictures are the same with and without at Sailors' Island, on open
 *   water and by the tornadoes, and a flight of 16,200 ticks ends well (Mac); a tick at Sailors' Island takes 27.9 ms for 29.8 and 18.1 for
 *   21.4 on open water (Steam Deck). SKIES_SHADOW=rewrites names no range there, by the rocks, a cloud wall or the tornadoes.
 */
int skies_gx_read_along(int on) {
    static int allowed = -1;
    if (allowed < 0) {
        const char *setting = getenv("SKIES_READ_ALONG");
        allowed = setting == NULL || strcmp(setting, "0") != 0;
    }
    if (on) {
        if (!allowed || array_read != ARRAY_READ_DRAIN || recording || along) {
            unsettled_count = 0;
            return 0;
        }
        skies_gx_end();
        settle_order();
        along = true;
        skies_gx_drain(); /* what was held until now, before any of it is written to */
        return 1;
    }
    if (along) {
        skies_gx_end();
        along = false; /* before the drain: what stays bound after it is the next draws', which are held */
        if (!holding) { /* or the scene's last writes are still to be done: the next drain has them */
            skies_gx_drain();
        }
        unsettled_count = 0;
    }
    return 0;
}

/* The arrays found to be late, by base: open addressing, doubled when half full. */
static uintptr_t *late_bases;
static u32 late_capacity;
static u32 late_count;

static u32 late_slot(uintptr_t base) {
    u64 hash = (u64)base * 0x9E3779B97F4A7C15ull;
    return (u32)(hash >> 32) & (late_capacity - 1);
}

static bool is_late(const void *base) {
    u32 at;
    if (array_read == ARRAY_READ_DRAIN) {
        return true;
    }
    if (late_count == 0) {
        return false;
    }
    for (at = late_slot((uintptr_t)base); late_bases[at] != 0; at = (at + 1) & (late_capacity - 1)) {
        if (late_bases[at] == (uintptr_t)base) {
            return true;
        }
    }
    return false;
}

static void mark_late(const void *base) {
    u32 at;
    if (is_late(base)) {
        return;
    }
    if ((late_count + 1) * 2 > late_capacity) {
        uintptr_t *old = late_bases;
        u32 old_capacity = late_capacity;
        late_capacity = late_capacity ? late_capacity * 2 : 64;
        late_bases = calloc(late_capacity, sizeof(*late_bases));
        if (late_bases == NULL) {
            skies_log(SKIES_LOG_FATAL, "skies::gx", "out of memory for late arrays");
            skies_exit(1);
        }
        for (u32 i = 0; i < old_capacity; i++) {
            if (old[i] != 0) {
                for (at = late_slot(old[i]); late_bases[at] != 0; at = (at + 1) & (late_capacity - 1)) {
                }
                late_bases[at] = old[i];
            }
        }
        free(old);
    }
    for (at = late_slot((uintptr_t)base); late_bases[at] != 0; at = (at + 1) & (late_capacity - 1)) {
    }
    late_bases[at] = (uintptr_t)base;
    late_count++;
    if (late_count <= 16) {
        skies_log(SKIES_LOG_INFO, "skies::gx", "the array at %p is rewritten after a draw uses it: its copies are now taken at drains",
                  base);
    }
}

static void window_add(const u8 *base, u8 *copy, u32 size, bool late, u64 hash) {
    if (window_count == window_capacity) {
        u32 capacity = window_capacity ? window_capacity * 2 : 256;
        WindowCopy *grown = realloc(window, capacity * sizeof(*window));
        if (grown == NULL) {
            skies_log(SKIES_LOG_FATAL, "skies::gx", "out of memory for array copies");
            skies_exit(1);
        }
        window = grown;
        window_capacity = capacity;
    }
    window[window_count++] = (WindowCopy){.base = base, .copy = copy, .size = size, .late = late, .hash = hash};
    if ((uintptr_t)base < window_lo) {
        window_lo = (uintptr_t)base;
    }
    if ((uintptr_t)base + size > window_hi) {
        window_hi = (uintptr_t)base + size;
    }
}

/* At every drain, before aurora is handed the held commands: fills the late copies from the
 * game's arrays, and marks late an array whose bytes changed since a copy was taken at a draw.
 * A drain heap_free could not avoid (its block was handed to the held commands) fills the
 * late copies early, and leaves the check to the next frame end or GXDrawDone. */
static void arrays_draining(void) {
    holding = false; /* aurora releases the hold */
    for (int attr = 0; along && attr < GX_VA_MAX_ATTR; attr++) {
        arrays[attr].set = 0; /* set again by the next draw that reads it, which looks again whether it is to be held */
    }
    if (free_drain) {
        bool filled = false;
        for (u32 i = 0; i < window_count; i++) {
            WindowCopy *entry = &window[i];
            if (entry->base != NULL && entry->late) {
                memcpy(entry->copy, entry->base, entry->size);
                entry->base = NULL;
                filled = true;
            }
        }
        if (filled) {
            window_number++; /* later draws take new copies */
        }
        return;
    }
    skies_gx_check_rewrites(); /* src/sdk/gx_objects.c */
    for (u32 i = 0; i < window_count; i++) {
        const WindowCopy *entry = &window[i];
        if (entry->base == NULL) {
            continue;
        }
        if (entry->late) {
            memcpy(entry->copy, entry->base, entry->size);
        } else if (array_read != ARRAY_READ_LEARNED) {
            continue;
        } else if (entry->copy != NULL ? memcmp(entry->copy, entry->base, entry->size) != 0
                                       : XXH3_64bits(entry->base, entry->size) != entry->hash) {
            mark_late(entry->base);
        }
    }
    window_count = 0;
    window_lo = UINTPTR_MAX;
    window_hi = 0;
    window_number++;
    /* The arrays aurora keeps reading in place: set again if now late, else checked again. */
    for (int attr = 0; attr < GX_VA_MAX_ATTR; attr++) {
        Array *array = &arrays[attr];
        if (!array->valid || array->set == 0 || array->snapshot != NULL || array->set > LATE_COPY_MAX ||
            array_read != ARRAY_READ_LEARNED) {
            continue;
        }
        if (is_late(array->base)) {
            array->set = 0;
        } else {
            window_add(array->base, NULL, array->set, false, XXH3_64bits(array->base, array->set));
        }
    }
}

/*
 * Display lists the game records. A recorded list keeps the game's array pointers (it is
 * drawn again later), so aurora reads those arrays in place when it reaches the call: the s37
 * Moon Stone Cannon steps a 108-byte array of scrolling texture coordinates, records a list
 * that uses it, and steps it again for the next list, four times a frame, calling them in
 * between; which version each call drew depended on where heap_free's waits landed (frame
 * 43866). So each recording remembers the arrays it set, and a call of it (in any later
 * frame: the game keeps some lists) treats them as the game's own draws would be: checked at the drain, and once
 * late, read only at the drain, by holding the commands until then (the list's pointers then
 * see the frame's last bytes, as the console's GPU does).
 */
typedef struct {
    const u8 *base; /* NULL once its block is freed */
    u32 size;
} ListArray;
typedef struct {
    const void *list;
    u32 count;
    u32 capacity;
    ListArray *arrays;
} RecordedList;
static RecordedList *recorded_lists;
static u32 recorded_capacity; /* a power of two; keys are never removed, only emptied */
static u32 recorded_keys;
static RecordedList *recording_list;
static uintptr_t recorded_lo = UINTPTR_MAX; /* the extent of the lists and their arrays */
static uintptr_t recorded_hi;

static u32 recorded_slot(const void *list, u32 capacity) {
    u64 hash = (u64)(uintptr_t)list * 0x9E3779B97F4A7C15ull;
    return (u32)(hash >> 32) & (capacity - 1);
}

static RecordedList *find_recorded(const void *list, bool add) {
    u32 at;
    if (recorded_capacity != 0) {
        for (at = recorded_slot(list, recorded_capacity); recorded_lists[at].list != NULL;
             at = (at + 1) & (recorded_capacity - 1)) {
            if (recorded_lists[at].list == list) {
                return &recorded_lists[at];
            }
        }
    }
    if (!add) {
        return NULL;
    }
    if ((recorded_keys + 1) * 2 > recorded_capacity) {
        RecordedList *old = recorded_lists;
        u32 old_capacity = recorded_capacity;
        recorded_capacity = recorded_capacity ? recorded_capacity * 2 : 256;
        recorded_lists = calloc(recorded_capacity, sizeof(*recorded_lists));
        if (recorded_lists == NULL) {
            skies_log(SKIES_LOG_FATAL, "skies::gx", "out of memory for recorded lists");
            skies_exit(1);
        }
        for (u32 i = 0; i < old_capacity; i++) {
            if (old[i].list != NULL) {
                for (at = recorded_slot(old[i].list, recorded_capacity); recorded_lists[at].list != NULL;
                     at = (at + 1) & (recorded_capacity - 1)) {
                }
                recorded_lists[at] = old[i];
            }
        }
        free(old);
    }
    for (at = recorded_slot(list, recorded_capacity); recorded_lists[at].list != NULL;
         at = (at + 1) & (recorded_capacity - 1)) {
    }
    recorded_lists[at].list = list;
    recorded_keys++;
    return &recorded_lists[at];
}

/* An array set while a list is being recorded. */
static void note_recorded_array(const u8 *base, u32 size) {
    RecordedList *entry = recording_list;
    if (entry->count == entry->capacity) {
        u32 capacity = entry->capacity ? entry->capacity * 2 : 8;
        ListArray *grown = realloc(entry->arrays, capacity * sizeof(*grown));
        if (grown == NULL) {
            skies_log(SKIES_LOG_FATAL, "skies::gx", "out of memory for recorded lists");
            skies_exit(1);
        }
        entry->arrays = grown;
        entry->capacity = capacity;
    }
    entry->arrays[entry->count++] = (ListArray){.base = base, .size = size};
    if ((uintptr_t)base < recorded_lo) {
        recorded_lo = (uintptr_t)base;
    }
    if ((uintptr_t)base + size > recorded_hi) {
        recorded_hi = (uintptr_t)base + size;
    }
}

static void choose_array_read(void);

/* A recorded list is called: its arrays are handed again, and checked at the drain, or, when
 * one is late, read at the drain (the commands are held until then). */
static void call_recorded_arrays(const void *list) {
    RecordedList *entry;
    bool late = false;

    if (recording || recorded_capacity == 0) {
        return;
    }
    entry = find_recorded(list, false);
    if (entry == NULL || entry->count == 0) {
        return;
    }
    if (array_read == ARRAY_READ_UNKNOWN) {
        choose_array_read();
    }
    if (array_read == ARRAY_READ_DRAW) {
        return;
    }
    for (u32 i = 0; i < entry->count; i++) {
        if (entry->arrays[i].base != NULL && is_late(entry->arrays[i].base)) {
            late = true;
        }
    }
    if (late) {
        hold(); /* before handing, so a free of these blocks drains the held commands */
    }
    for (u32 i = 0; i < entry->count; i++) {
        const ListArray *array = &entry->arrays[i];
        if (array->base == NULL) {
            continue;
        }
        skies_gx_hand(array->base, array->size); /* src/sdk/gx_objects.c */
        if (!late && array->size <= LATE_COPY_MAX) {
            window_add(array->base, NULL, array->size, false, XXH3_64bits(array->base, array->size));
        }
    }
}

/* heap_free is about to free (and, in debug builds, poison) a block: the late copies of it are
 * filled now, and no copy compares against it at the drain. */
void skies_gx_arrays_freeing(const void *block, size_t size) {
    const uintptr_t begin = (uintptr_t)block;
    const uintptr_t end = begin + size;
    skies_gx_rewrites_freeing(block, size); /* src/sdk/gx_objects.c */
    if (array_read == ARRAY_READ_LEARNED && recorded_keys != 0 && end > recorded_lo && begin < recorded_hi) {
        /* A list in the block is gone; arrays in it are not read again through a list. */
        for (u32 i = 0; i < recorded_capacity; i++) {
            RecordedList *entry = &recorded_lists[i];
            if (entry->list != NULL && (uintptr_t)entry->list >= begin && (uintptr_t)entry->list < end) {
                entry->count = 0;
                continue;
            }
            for (u32 j = 0; j < entry->count; j++) {
                if (entry->arrays[j].base != NULL && (uintptr_t)entry->arrays[j].base >= begin &&
                    (uintptr_t)entry->arrays[j].base < end) {
                    entry->arrays[j].base = NULL;
                }
            }
        }
    }
    for (int attr = 0; attr < GX_VA_MAX_ATTR; attr++) {
        /* Set again at its next use, and not checked at the drain. */
        if (arrays[attr].valid && (uintptr_t)arrays[attr].base >= begin && (uintptr_t)arrays[attr].base < end) {
            arrays[attr].set = 0;
            arrays[attr].snapshot = NULL;
        }
    }
    if (window_count == 0 || end <= window_lo || begin >= window_hi) {
        return;
    }
    for (u32 i = 0; i < window_count; i++) {
        WindowCopy *entry = &window[i];
        if (entry->base != NULL && (uintptr_t)entry->base < end && (uintptr_t)entry->base + entry->size > begin) {
            if (entry->late) {
                memcpy(entry->copy, entry->base, entry->size);
            }
            entry->base = NULL;
        }
    }
}

static void choose_array_read(void) {
    const char *setting = getenv("SKIES_ARRAY_READ");
    if (setting != NULL && strcmp(setting, "learned") == 0) {
        array_read = ARRAY_READ_LEARNED;
    } else if (setting != NULL && strcmp(setting, "draw") == 0) {
        array_read = ARRAY_READ_DRAW;
    } else {
        array_read = ARRAY_READ_DRAIN;
    }
    GXAuroraSetDrainHook(arrays_draining);
}

/* SKIES_ARRAY_READ=drain (the default): a draw holds the commands until the next frame end or
 * GXDrawDone, so aurora reads every array, and texture, the draw points at in place then, as
 * the console's GPU reads it after the CPU has moved on. Nothing is copied or checked. */
static void hold_draws(void) {
    if (array_read == ARRAY_READ_UNKNOWN) {
        choose_array_read();
    }
    if (array_read == ARRAY_READ_DRAIN && !recording) {
        hold();
    }
}

/* Sets an array to at least `size` bytes, growing it ahead of later primitives. */
static void set_array(int attr, u32 size) {
    Array *array = &arrays[attr];

    if (array->snapshot != NULL) {
        if (array->set != 0 && array->snapshot_window == window_number) {
            /* A late copy set here, filled at this drain: keep it while it reaches. */
            if (array->set >= size) {
                return;
            }
        } else {
            /* Aurora has a copy: give it the game's array again. */
            array->set = 0;
        }
        array->snapshot = NULL;
    }
    if (!array->valid || array->set >= size) {
        return;
    }
    if (size < array->set * 2) {
        size = array->set * 2;
    }
    if (size > array->bound) {
        size = array->bound;
    }
    array->set = size;
    if (array_read == ARRAY_READ_UNKNOWN) {
        choose_array_read();
    }
    if (array_read == ARRAY_READ_LEARNED && !recording && size <= LATE_COPY_MAX) {
        if (is_late(array->base)) {
            u8 *copy = snapshot_alloc(size);
            hold();
            window_add(array->base, copy, size, true, 0);
            array->snapshot = copy;
            array->snapshot_size = size;
            array->snapshot_late = true;
            array->snapshot_window = window_number;
            GXSetArray((GXAttr)attr, copy, size, array->stride, array->little_endian);
            return;
        }
        window_add(array->base, NULL, size, false, XXH3_64bits(array->base, size));
    }
    if (along && is_unsettled(array->base, size)) {
        hold_now();
    }
    skies_gx_hand(array->base, size); /* src/sdk/gx_objects.c */
    if (recording && recording_list != NULL) {
        note_recorded_array(array->base, size);
    }
    GXSetArray((GXAttr)attr, array->base, size, array->stride, array->little_endian);
}

/* After a drain, the arrays aurora holds are handed again: later commands may read them
 * (skies_gx_drained, src/sdk/gx_objects.c). */
void skies_gx_hand_bound_arrays(void) {
    for (int attr = 0; attr < GX_VA_MAX_ATTR; attr++) {
        if (arrays[attr].valid && arrays[attr].set != 0) {
            skies_gx_hand(arrays[attr].base, arrays[attr].set);
        }
    }
}

/* Sets every pending array to its bound (before a display list that may index it). */
static void set_all_arrays(void) {
    for (int attr = 0; attr < GX_VA_MAX_ATTR; attr++) {
        set_array(attr, arrays[attr].bound);
    }
}

static void forget_arrays(void) {
    for (int attr = 0; attr < GX_VA_MAX_ATTR; attr++) {
        arrays[attr].set = 0;
        arrays[attr].snapshot = NULL;
    }
}

/* Hands aurora a copy of the first `size` bytes of the array, unless the copy it has
 * already holds those bytes (taken at a draw) or will be filled at this drain (late). */
static void snapshot_array(int attr, u32 size) {
    Array *array = &arrays[attr];
    bool late;
    u8 *copy;

    if (array_read == ARRAY_READ_UNKNOWN) {
        choose_array_read();
    }
    late = array_read != ARRAY_READ_DRAW && is_late(array->base);
    /* A copy from before the last drain is not reused: the drain has checked it, and its
     * chunk may be reused frames later. */
    if (array->snapshot != NULL && array->snapshot_window == window_number && array->snapshot_size >= size &&
        array->snapshot_late == late && (late || memcmp(array->snapshot, array->base, size) == 0)) {
        return;
    }
    copy = snapshot_alloc(size);
    if (late) {
        hold();
    } else {
        memcpy(copy, array->base, size);
    }
    if (array_read != ARRAY_READ_DRAW) {
        window_add(array->base, copy, size, late, 0);
    }
    array->snapshot = copy;
    array->snapshot_size = size;
    array->snapshot_late = late;
    array->snapshot_window = window_number;
    array->set = 0;
    GXSetArray((GXAttr)attr, copy, size, array->stride, array->little_endian);
}

static u32 component_size(u32 type) {
    switch (type) {
    case GX_U8:
    case GX_S8:
        return 1;
    case GX_U16:
    case GX_S16:
        return 2;
    default:
        return 4;
    }
}

static u32 colour_size(u32 type) {
    switch (type) {
    case GX_RGB565:
    case GX_RGBA4:
        return 2;
    case GX_RGB8:
    case GX_RGBA6:
        return 3;
    default:
        return 4;
    }
}

/* The bytes one attribute takes in a vertex of `format`, and how many indices. */
static u32 attribute_size(GXVtxFmt format, int attr, u32 *indices) {
    u32 type = descriptor[attr];
    u32 count = formats[format][attr].count;
    u32 comp = formats[format][attr].type;

    *indices = 0;
    if (type == GX_NONE) {
        return 0;
    }
    if (type == GX_INDEX8 || type == GX_INDEX16) {
        *indices = attr == GX_VA_NRM && count == GX_NRM_NBT3 ? 3 : 1;
        return *indices * (type == GX_INDEX8 ? 1 : 2);
    }
    if (attr < GX_VA_POS) {
        return 1; /* matrix indices */
    }
    switch (attr) {
    case GX_VA_POS:
        return component_size(comp) * (count == GX_POS_XY ? 2 : 3);
    case GX_VA_NRM:
        return component_size(comp) * (count == GX_NRM_XYZ ? 3 : 9);
    case GX_VA_CLR0:
    case GX_VA_CLR1:
        return colour_size(comp);
    default:
        return component_size(comp) * (count == GX_TEX_S ? 1 : 2);
    }
}

/* The layout of `format`, worked out now if it is not known. */
static const Layout *layout_of(GXVtxFmt format) {
    Layout *layout = &layouts[format];

    if (!layout->valid) {
        layout->size = 0;
        for (int attr = 0; attr <= GX_VA_TEX7; attr++) {
            layout->offsets[attr] = layout->size;
            layout->size += attribute_size(format, attr, &layout->counts[attr]);
        }
        layout->valid = true;
    }
    return layout;
}

/* Sets the arrays the open primitive indexes, to the sizes its indices reach. */
/* Raises highest[attr] to the highest index each indexed attribute reads in `vertices`
 * vertices of the layout's size. */
static void scan_indices(const Layout *layout, const u8 *data, u32 vertices, u32 highest[GX_VA_MAX_ATTR]) {
    for (int attr = GX_VA_POS; attr <= GX_VA_TEX7; attr++) {
        bool wide = descriptor[attr] == GX_INDEX16;
        u32 count = layout->counts[attr];
        u32 top = highest[attr];

        if (count == 0) {
            continue;
        }
        for (u32 v = 0; v < vertices; v++) {
            const u8 *index = data + v * layout->size + layout->offsets[attr];
            for (u32 i = 0; i < count; i++) {
                u32 value = wide ? (u32)index[2 * i] << 8 | index[2 * i + 1] : index[i];
                if (value > top) {
                    top = value;
                }
            }
        }
        highest[attr] = top;
    }
}

/* Sets each array the layout indexes to the size its highest index reaches. */
static void set_reached_arrays(const Layout *layout, const u32 highest[GX_VA_MAX_ATTR]) {
    for (int attr = GX_VA_POS; attr <= GX_VA_TEX7; attr++) {
        u32 used;
        if (layout->counts[attr] == 0 || !arrays[attr].valid) {
            continue;
        }
        used = (highest[attr] + 1) * (arrays[attr].stride ? arrays[attr].stride : 1);
        if (array_read != ARRAY_READ_DRAIN && used <= SNAPSHOT_MAX && used <= arrays[attr].bound && !recording) {
            snapshot_array(attr, used);
        } else {
            set_array(attr, used);
        }
    }
}

/* Sets the arrays the open primitive indexes, to the sizes its indices reach. */
static void set_used_arrays(void) {
    const Layout *layout = layout_of(pending.format);
    const u32 size = layout->size;
    u32 highest[GX_VA_MAX_ATTR] = {0};

    hold_draws();

    if (size == 0 || pending.length != size * pending.vertices) {
        static int warned;
        if (!warned) {
            warned = 1;
            skies_log(SKIES_LOG_WARNING, "skies::gx",
                      "a primitive's %u bytes are not %u vertices of %u bytes; its arrays are set to their bounds",
                      pending.length, pending.vertices, size);
        }
        set_all_arrays();
        return;
    }
    scan_indices(layout, pending.data, pending.vertices, highest);
    set_reached_arrays(layout, highest);
}

/*
 * A display list's arrays. Called lists used to set every array to its bound (up to 65,536
 * entries, to the end of its memory), since the indices are inside the list: aurora then read
 * whole blocks, and arrays too big to copy were read in place, when its decoder got there
 * (the s37 Moon Stone Cannon's scrolling texture coordinates, frame 43866). A list made of
 * primitives, BP and XF loads and NOPs (the disc models' lists) is read for the highest index
 * each attribute takes, under the current descriptor and formats, and its arrays are set to
 * what that reaches, as for a primitive the game draws itself (copied when small). A list
 * holding anything else (a CP load that changes the layout, an indexed matrix load, a call,
 * a host command of a list aurora recorded) sets every array to its bound as before.
 * SKIES_LIST_REACH=0 always does.
 */
static bool list_reach(const u8 *list, u32 length, u32 highest[GX_VA_MAX_ATTR], u32 formats_used[1]) {
    u32 at = 0;
    while (at < length) {
        const u8 op = list[at];
        if (op == 0x00 || op == 0x48) { /* NOP, invalidate the vertex cache */
            at += 1;
        } else if (op == 0x61) { /* BP load */
            at += 5;
        } else if (op == 0x10) { /* XF load: a header word, then count + 1 words */
            u32 header;
            if (length - at < 5) {
                return false;
            }
            header = (u32)list[at + 1] << 24 | (u32)list[at + 2] << 16 | (u32)list[at + 3] << 8 | list[at + 4];
            at += 5 + 4 * ((header >> 16) + 1);
        } else if (op >= 0x80 && op <= 0xBF) { /* a primitive: vertex format, count, vertices */
            const GXVtxFmt format = (GXVtxFmt)(op & 7);
            const Layout *layout = layout_of(format);
            u32 vertices;
            if (length - at < 3 || layout->size == 0) {
                return false;
            }
            vertices = (u32)list[at + 1] << 8 | list[at + 2];
            if ((u64)vertices * layout->size > length - at - 3) {
                return false;
            }
            scan_indices(layout, list + at + 3, vertices, highest);
            formats_used[0] |= 1u << format;
            at += 3 + vertices * layout->size;
        } else {
            return false;
        }
    }
    return at == length;
}

static int list_reach_setting = -1;

/* Sets the arrays a called display list reads (list_reach), or all of them to their bounds. */
static void set_list_arrays(const void *list, u32 length) {
    u32 highest[GX_VA_MAX_ATTR] = {0};
    u32 formats_used = 0;

    hold_draws();

    if (list_reach_setting < 0) {
        const char *setting = getenv("SKIES_LIST_REACH");
        list_reach_setting = !(setting != NULL && strcmp(setting, "0") == 0);
    }
    if (!list_reach_setting || recording || list == NULL || !list_reach(list, length, highest, &formats_used)) {
        if (along) {
            hold_now(); /* it may set arrays of its own */
        }
        set_all_arrays();
        return;
    }
    /* What the list's formats index, to the highest index any of its primitives reads. */
    for (int format = 0; format < GX_MAX_VTXFMT; format++) {
        if (formats_used & (1u << format)) {
            set_reached_arrays(layout_of((GXVtxFmt)format), highest);
        }
    }
    /* The matrix and light arrays no primitive indexes, as before. */
    for (int attr = GX_VA_TEX7 + 1; attr < GX_VA_MAX_ATTR; attr++) {
        set_array(attr, arrays[attr].bound);
    }
}

/* A direct position component of the open primitive, big-endian, as a float. */
static float read_position(const u8 *p, u32 type, u8 frac) {
    u32 word;
    float value;

    switch (type) {
    case GX_U8:
        return ldexpf((float)p[0], -frac);
    case GX_S8:
        return ldexpf((float)(s8)p[0], -frac);
    case GX_U16:
        return ldexpf((float)(u16)(p[0] << 8 | p[1]), -frac);
    case GX_S16:
        return ldexpf((float)(s16)(p[0] << 8 | p[1]), -frac);
    default:
        word = (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3];
        memcpy(&value, &word, sizeof(value));
        return value;
    }
}

static void write_position(u8 *p, u32 type, u8 frac, float value) {
    float scaled = ldexpf(value, frac);
    u32 word;

    switch (type) {
    case GX_U8:
        p[0] = (u8)fminf(fmaxf(roundf(scaled), 0.0f), 255.0f);
        return;
    case GX_S8:
        p[0] = (u8)(s8)fminf(fmaxf(roundf(scaled), -128.0f), 127.0f);
        return;
    case GX_U16:
        word = (u32)fminf(fmaxf(roundf(scaled), 0.0f), 65535.0f);
        break;
    case GX_S16:
        word = (u16)(s16)fminf(fmaxf(roundf(scaled), -32768.0f), 32767.0f);
        break;
    default:
        memcpy(&word, &value, sizeof(word));
        p[0] = (u8)(word >> 24);
        p[1] = (u8)(word >> 16);
        p[2] = (u8)(word >> 8);
        p[3] = (u8)word;
        return;
    }
    p[0] = (u8)(word >> 8);
    p[1] = (u8)word;
}

/*
 * Widescreen (src/features/graphics/widescreen.c): each quad, triangle or line of a 2D
 * primitive, or a strip or fan whole, that spans the screen's width is stretched to the wide
 * frame's, drawn now or recorded into a display list. Only direct positions are
 * rewritten; a primitive whose positions are indexed (shared with other draws) is left
 * as it is. Returns 0 when none was moved, 2 when one was pinned to an edge
 * (skies_widescreen_pin), 1 when one was otherwise moved (stretched).
 */
static int widen_2d(void) {
    const u32 *offsets;
    u32 size;
    u32 group;
    u32 type;
    u32 width;
    u8 frac;
    bool xyz;
    int widened = 0;

    /* A primitive recorded into a display list under the 2D projection is stretched as
     * it is recorded, read through the matrices loaded before the recording and in it
     * (skies_widescreen_record). */
    if (!skies_widescreen_2d() || descriptor[GX_VA_POS] != GX_DIRECT) {
        return 0;
    }
    offsets = layout_of(pending.format)->offsets;
    size = layout_of(pending.format)->size;
    if (size == 0 || pending.vertices == 0 || pending.length != size * pending.vertices) {
        return 0;
    }
    switch (pending.primitive) {
    case GX_QUADS:
        group = 4;
        break;
    case GX_TRIANGLES:
        group = 3;
        break;
    case GX_LINES:
        group = 2;
        break;
    case GX_POINTS:
        return 0;
    default: /* strips and fans: the whole primitive */
        group = pending.vertices;
        break;
    }
    if (group > SKIES_WIDESCREEN_VERTICES) {
        return 0; /* longer than any screen-wide sheet the game draws */
    }
    type = formats[pending.format][GX_VA_POS].type;
    frac = formats[pending.format][GX_VA_POS].frac;
    xyz = formats[pending.format][GX_VA_POS].count == GX_POS_XYZ;
    width = component_size(type);
    for (u32 first = 0; first + group <= pending.vertices; first += group) {
        static float x[SKIES_WIDESCREEN_VERTICES], y[SKIES_WIDESCREEN_VERTICES], z[SKIES_WIDESCREEN_VERTICES];
        static u8 ids[SKIES_WIDESCREEN_VERTICES];
        bool indexed = descriptor[GX_VA_PNMTXIDX] == GX_DIRECT;

        for (u32 v = 0; v < group; v++) {
            const u8 *vertex = pending.data + (first + v) * size;
            const u8 *position = vertex + offsets[GX_VA_POS];

            ids[v] = indexed ? vertex[offsets[GX_VA_PNMTXIDX]] : 0;
            x[v] = read_position(position, type, frac);
            y[v] = read_position(position + width, type, frac);
            z[v] = xyz ? read_position(position + 2 * width, type, frac) : 0.0f;
        }
        if (skies_trace_2d_callers_on() && !skies_trace_2d_stretched_on()) {
            skies_widescreen_trace((int)group, x, y, z, indexed ? ids : NULL, skies_gx_texture(GX_TEXMAP0));
        }
        static float traced_x[SKIES_WIDESCREEN_VERTICES];
        const bool trace_stretched = skies_trace_2d_stretched_on() && descriptor[GX_VA_TEX0] != GX_NONE;
        if (trace_stretched) {
            memcpy(traced_x, x, sizeof(float) * group);
        }
        const int moved = skies_widescreen_stretch((int)group, x, y, z, indexed ? ids : NULL);
        if (trace_stretched && moved == 1 && skies_widescreen_stretched()) {
            /* --trace-2d-stretched: a textured primitive the stretch widened, as drawn
             * before it. */
            skies_widescreen_trace((int)group, traced_x, y, z, indexed ? ids : NULL, skies_gx_texture(GX_TEXMAP0));
        }
        if (moved) {
            for (u32 v = 0; v < group; v++) {
                u8 *position = pending.data + (first + v) * size + offsets[GX_VA_POS];

                write_position(position, type, frac, x[v]);
                if (moved == 2) { /* pinned: the move may have a y and z part (a turned piece) */
                    write_position(position + width, type, frac, y[v]);
                    if (xyz) {
                        write_position(position + 2 * width, type, frac, z[v]);
                    }
                }
            }
            widened = moved == 2 ? 2 : widened == 0 ? 1 : widened;
        }
    }
    return widened;
}

/* A vertex of a picture being cut (cut_picture): the drawn vertex it is made from, and what
 * runs along the quad. */
typedef struct CutVertex {
    const u8 *from;
    float x, y, u, v;
    float colour[4];
} CutVertex;

/* The most vertices cut_picture writes for a quad: each of its two triangles cut at both edges
 * (5 corners, 3 triangles) and 2 triangles beyond each edge. */
#define CUT_VERTICES (2 * (3 + 2 * 2) * 3)

/* Cuts a polygon of up to `count` corners at the line x = line, keeping the side where
 * (x - line) * keep is not negative. Returns the corners left, at most count + 1. */
static u32 cut_at(const CutVertex *in, u32 count, float line, float keep, CutVertex *out) {
    u32 left = 0;

    for (u32 i = 0; i < count; i++) {
        const CutVertex *a = &in[i];
        const CutVertex *b = &in[(i + 1) % count];
        const float da = (a->x - line) * keep;
        const float db = (b->x - line) * keep;

        if (da >= 0.0f) {
            out[left++] = *a;
        }
        if ((da > 0.0f && db < 0.0f) || (da < 0.0f && db > 0.0f)) {
            const float t = da / (da - db);
            CutVertex *c = &out[left++];

            *c = *a;
            c->x = line; /* exactly: cut_picture finds the cut edge by it */
            c->y = a->y + (b->y - a->y) * t;
            c->u = a->u + (b->u - a->u) * t;
            c->v = a->v + (b->v - a->v) * t;
            for (int k = 0; k < 4; k++) {
                c->colour[k] = a->colour[k] + (b->colour[k] - a->colour[k]) * t;
            }
        }
    }
    return left;
}

/*
 * cut_picture (port; widen_art): one quad of a full-screen picture in a wide frame.
 *
 * In: out, where the vertices go (room for CUT_VERTICES); the quad's four vertices as drawn,
 *   and the two triangles the game's quad is (six corner numbers); per corner, whether it is at
 *   the low u, the x its side is cut at (main_x), and the x and u its side grows to
 *   (skies_widescreen_picture_sides).
 * Out: the vertices written, as triangles.
 * Side effects: none. Each triangle is cut at the two edges, its colours and texture
 *   coordinates taken at the cut, so what is inside the edges is what 4:3 shows. (Moving the
 *   corners in and keeping their colours squeezed the emblem's fade into the narrower picture:
 *   too bright on the right, in 1.x and 2.0.) Past an edge, each piece of it is drawn out to
 *   the side in its own colours, repeating the texel column there.
 */
static u32 cut_picture(u8 *out, const u8 *const vertex[4], const u32 *triangles, const int *low, const float *main_x,
                       const float *grown_x, const float *grown_u) {
    const Layout *layout = layout_of(pending.format);
    const u32 *offsets = layout->offsets;
    const u32 size = layout->size;
    const u32 ptype = formats[pending.format][GX_VA_POS].type;
    const u8 pfrac = formats[pending.format][GX_VA_POS].frac;
    const u32 pwidth = component_size(ptype);
    const u32 ttype = formats[pending.format][GX_VA_TEX0].type;
    const u8 tfrac = formats[pending.format][GX_VA_TEX0].frac;
    const u32 twidth = component_size(ttype);
    /* The game's 2D strips have packed RGBA8 colours; another kind keeps its corner's. */
    const bool coloured = descriptor[GX_VA_CLR0] == GX_DIRECT && formats[pending.format][GX_VA_CLR0].type == GX_RGBA8;
    float line[2] = {0.0f, 0.0f}, far_x[2] = {0.0f, 0.0f}, far_u[2] = {0.0f, 0.0f}; /* low u's side, high u's */
    u32 written = 0;

    for (u32 v = 0; v < 4; v++) {
        const int side = low[v] ? 0 : 1;

        line[side] = main_x[v];
        far_x[side] = grown_x[v];
        far_u[side] = grown_u[v];
    }
    for (u32 t = 0; t < 6; t += 3) {
        CutVertex whole[3], half[4], piece[5];
        CutVertex corners[(3 + 2 * 2) * 3];
        const float inward = line[1] > line[0] ? 1.0f : -1.0f;
        u32 count;
        u32 used = 0;

        for (u32 i = 0; i < 3; i++) {
            const u8 *from = vertex[triangles[t + i]];

            memset(&whole[i], 0, sizeof(whole[i]));
            whole[i].from = from;
            whole[i].x = read_position(from + offsets[GX_VA_POS], ptype, pfrac);
            whole[i].y = read_position(from + offsets[GX_VA_POS] + pwidth, ptype, pfrac);
            whole[i].u = read_position(from + offsets[GX_VA_TEX0], ttype, tfrac);
            whole[i].v = read_position(from + offsets[GX_VA_TEX0] + twidth, ttype, tfrac);
            for (int side = 0; side < 2; side++) {
                if (fabsf(whole[i].x - line[side]) <= 2e-3f) {
                    whole[i].x = line[side]; /* a side that is not cut: its edge is the quad's own */
                }
            }
            for (u32 k = 0; coloured && k < 4; k++) {
                whole[i].colour[k] = (float)from[offsets[GX_VA_CLR0] + k];
            }
        }
        count = cut_at(whole, 3, line[0], inward, half);
        count = cut_at(half, count, line[1], -inward, piece);
        for (u32 i = 2; i < count; i++) {
            corners[used++] = piece[0];
            corners[used++] = piece[i - 1];
            corners[used++] = piece[i];
        }
        for (u32 i = 0; count >= 3 && i < count; i++) {
            const CutVertex *a = &piece[i];
            const CutVertex *b = &piece[(i + 1) % count];

            for (int side = 0; side < 2; side++) {
                CutVertex near_a, near_b, far_a, far_b;

                if (a->x != line[side] || b->x != line[side] || a->y == b->y) {
                    continue;
                }
                near_a = *a;
                near_b = *b;
                near_a.u = near_b.u = far_u[side];
                far_a = near_a;
                far_b = near_b;
                far_a.x = far_b.x = far_x[side];
                /* Turned as the piece it carries on. */
                corners[used++] = near_b;
                corners[used++] = near_a;
                corners[used++] = far_a;
                corners[used++] = near_b;
                corners[used++] = far_a;
                corners[used++] = far_b;
            }
        }
        for (u32 i = 0; i < used; i++) {
            u8 *copy = out + written * size;

            memcpy(copy, corners[i].from, size);
            write_position(copy + offsets[GX_VA_POS], ptype, pfrac, corners[i].x);
            write_position(copy + offsets[GX_VA_POS] + pwidth, ptype, pfrac, corners[i].y);
            write_position(copy + offsets[GX_VA_TEX0], ttype, tfrac, corners[i].u);
            write_position(copy + offsets[GX_VA_TEX0] + twidth, ttype, tfrac, corners[i].v);
            for (u32 k = 0; coloured && k < 4; k++) {
                copy[offsets[GX_VA_CLR0] + k] = (u8)(corners[i].colour[k] + 0.5f);
            }
            written++;
        }
    }
    return written;
}

/*
 * widen_art: draws a 2D picture as itself plus a growing quad at each side.
 *
 * Game: none (port; called by skies_gx_end for each closed 2D primitive in a wide frame).
 * In: the pending primitive: a 2D quad or 4-vertex strip with direct positions and
 *   texture coordinates, textured from GX_TEXMAP0 (the map the game's 2D pictures use).
 * Out: whether it was widened, so the stretch leaves it alone and it is not cut to 4:3.
 * Side effects: rewrites the pending primitive as triangles, split along the diagonal
 *   the game's quad or strip was (the emblem's four corners have four colours, which
 *   blend along it). Wide art (widescreen.c, skies_widescreen_art), a texture a
 *   --textures pack replaces with a wider image, keeps its place with its u remapped
 *   onto the wide image, and gains a quad at each side that grows: the side's edge
 *   vertices, copied at the edge and moved out, so the added texels show at the quad's
 *   scale in the edge's colours. A full-screen picture with no wide art, drawn while
 *   skies_widescreen_picture is on (the boot intro's text, the story pans, the emblem),
 *   is cut at the 4:3 edges (skies_widescreen_picture_sides, cut_picture), its colours
 *   taken at the cut, and its sides repeat the texel column at each 4:3 edge out to the
 *   wide frame's sides, where the stretch would have widened the picture.
 * Confirmed: the emblem and the five story pans with the wide-art pack (2026-11-15);
 *   the intro text, pans and emblem in picture mode at 16:9 and 21:9 (2026-11-23,
 *   docs/widescreen.md).
 */
static bool widen_art(void) {
    static u8 *out;
    static u32 out_capacity;
    const u32 *offsets;
    u32 size;
    u32 length = 0;
    const GXTexObj *texture;
    bool grown = false;
    const bool art = skies_widescreen_art_loaded() != 0;
    const bool pictures = skies_widescreen_picture_on() != 0;

    if (!art && !pictures) {
        return false; /* no pack, or none of its images is wide art; no picture drawn */
    }
    if (descriptor[GX_VA_POS] != GX_DIRECT || descriptor[GX_VA_TEX0] != GX_DIRECT ||
        formats[pending.format][GX_VA_TEX0].count != GX_TEX_ST) {
        return false;
    }
    if (pending.primitive != GX_QUADS && !(pending.primitive == GX_TRIANGLESTRIP && pending.vertices == 4)) {
        return false;
    }
    texture = skies_gx_texture(GX_TEXMAP0);
    if (texture == NULL) {
        return false;
    }
    offsets = layout_of(pending.format)->offsets;
    size = layout_of(pending.format)->size;
    if (size == 0 || pending.vertices % 4 != 0 || pending.length != size * pending.vertices) {
        return false;
    }
    if (out_capacity < size * pending.vertices / 4 * CUT_VERTICES) {
        out_capacity = size * pending.vertices / 4 * CUT_VERTICES; /* wide art needs 18: three quads */
        out = realloc(out, out_capacity);
        if (out == NULL) {
            out_capacity = 0;
            return false;
        }
    }
    {
        const u32 ptype = formats[pending.format][GX_VA_POS].type;
        const u8 pfrac = formats[pending.format][GX_VA_POS].frac;
        const u32 width = component_size(ptype);
        const u32 ttype = formats[pending.format][GX_VA_TEX0].type;
        const u8 tfrac = formats[pending.format][GX_VA_TEX0].frac;
        const bool strip = pending.primitive == GX_TRIANGLESTRIP;
        /* A strip's vertices in a quad's order, and each primitive's two triangles in
         * that order, so the corner colours blend across the same diagonal as drawn. */
        static const u32 strip_order[4] = {0, 1, 3, 2};
        static const u32 strip_triangles[6] = {0, 1, 3, 3, 1, 2};
        static const u32 quad_triangles[6] = {0, 1, 2, 0, 2, 3};
        const u32 *triangles = strip ? strip_triangles : quad_triangles;

        for (u32 first = 0; first < pending.vertices; first += 4) {
            const u8 *vertex[4];
            const u8 *corner[4];
            float x[4], y[4], u[4], kept[4], grown_x[4], grown_u[4];
            float corner_x[4], corner_u[4], main_x[4];
            bool moved[4];
            int low[4];
            int sides;

            for (u32 v = 0; v < 4; v++) {
                vertex[v] = pending.data + (first + (strip ? strip_order[v] : v)) * size;
                x[v] = read_position(vertex[v] + offsets[GX_VA_POS], ptype, pfrac);
                y[v] = read_position(vertex[v] + offsets[GX_VA_POS] + width, ptype, pfrac);
                u[v] = read_position(vertex[v] + offsets[GX_VA_TEX0], ttype, tfrac);
            }
            sides = art ? skies_widescreen_art(texture, 4, x, u, low, kept, grown_x, grown_u) : 0;
            if (sides == 0 && pictures) {
                /* A full-screen picture without wide art (skies_widescreen_picture): drawn
                 * as at 4:3, its edge texel columns repeated out to the sides. */
                sides = skies_widescreen_picture_sides(texture, 4, x, u, low, main_x, kept, grown_x, grown_u);
                if (sides != 0) {
                    length += cut_picture(out + length, vertex, triangles, low, main_x, grown_x, grown_u) * size;
                    grown = true;
                    continue;
                }
            }
            /* The quad as drawn (its u remapped when it is wide art), then each growing
             * side: its vertices moved out; the others replaced by their partner on that
             * side (the one at the nearest y), left at the edge. */
            for (int part = -1; part < 2; part++) {
                if (part >= 0 && (sides & (1 << part)) == 0) {
                    continue;
                }
                for (u32 v = 0; v < 4; v++) {
                    const int on_side = part >= 0 && low[v] == (part == 0);
                    u32 from = v;

                    if (part >= 0 && !on_side) {
                        float best = 1e30f;
                        for (u32 p = 0; p < 4; p++) {
                            if (low[p] == (part == 0) && fabsf(y[p] - y[v]) < best) {
                                best = fabsf(y[p] - y[v]);
                                from = p;
                            }
                        }
                    }
                    corner[v] = vertex[from];
                    moved[v] = on_side;
                    corner_x[v] = on_side ? grown_x[v] : x[from];
                    corner_u[v] = on_side ? grown_u[v] : kept[from];
                }
                for (u32 t = 0; t < 6; t++) {
                    const u32 v = triangles[t];
                    u8 *copy = out + length;

                    memcpy(copy, corner[v], size);
                    if (moved[v]) {
                        write_position(copy + offsets[GX_VA_POS], ptype, pfrac, corner_x[v]);
                    }
                    if (sides != 0) {
                        write_position(copy + offsets[GX_VA_TEX0], ttype, tfrac, corner_u[v]);
                    }
                    length += size;
                }
            }
            grown = grown || sides != 0;
        }
    }
    if (!grown) {
        return false;
    }
    if (pending.capacity < length) {
        u8 *data = realloc(pending.data, length);
        if (data == NULL) {
            return false;
        }
        pending.data = data;
        pending.capacity = length;
    }
    memcpy(pending.data, out, length);
    pending.length = length;
    pending.vertices = (u16)(length / size);
    pending.primitive = GX_TRIANGLES;
    return true;
}

/*
 * Joining a model's strips (port; SKIES_JOIN=0 leaves each as the game sends it).
 * Game: a model's drawer sends each strip as a primitive of its own, about five vertices, and before it points the
 *   texture coordinate array at that strip's own. By Sailors' Island a tick had 6,572 of them, each read by the decoder,
 *   paired with the tick before's and read again for each picture: about 3 us a strip on a Steam Deck (2027-01-01).
 * A strip that follows another with no GX call between them but that GXSetArray goes on the end of it: two corners are
 *   repeated between them (three after an odd one, so the winding stays), whose triangles have no area. The strips'
 *   coordinates lie in one list, a halfword or two between them, so the run's array is the first one's, read with a stride
 *   of a halfword, and the later strips' indices are counted from there: it stays the game's own memory, read at the drain
 *   and blended between ticks by where it lies.
 * Only within an item of the scene path with pictures between ticks.
 */
enum { JOIN_MOST = 4096, JOIN_STEP = 2 }; /* JOIN_STEP: the run's own stride */

extern int skies_scene_drawing_item(void);
extern int skies_over_world_map(void); /* src/features/graphics/real_clouds.cpp */

/* Only over the world map so far: a body's strips elsewhere each turn on their own between two ticks. */
static bool join_here(void) { return skies_scene_drawing_item() && skies_over_world_map(); }

static bool join_allowed(void) {
    static int allowed = -1;
    if (allowed < 0) {
        const char *setting = getenv("SKIES_JOIN");
        allowed = setting == NULL || strcmp(setting, "0") != 0;
    }
    return allowed != 0;
}

static u32 join_uv_size(void) {
    return component_size(formats[pending.format][GX_VA_TEX0].type) * (formats[pending.format][GX_VA_TEX0].count == GX_TEX_ST ? 2 : 1);
}

static u32 join_index(const u8 *vertex, u32 at) { return (u32)vertex[at] << 8 | vertex[at + 1]; }

/* The strips seen, by where their coordinates lie. */
enum { JOIN_STRIPS = 32768, JOIN_AWAY = 8 }; /* a strip not asked for in so many fields is a new one */
typedef struct {
    const u8 *base;
    u64 hash;
    u32 frame;
    bool changes;
} JoinStrip;
static JoinStrip join_strips[JOIN_STRIPS];

/* Whether the open strip's coordinates are the tick before's, or it is new. Water that runs changes them each tick, and is
 * left by itself from then on: aurora blends such coordinates between two ticks, and only in an array with the game's own
 * stride (array_bytes, extern/aurora/lib/gx/replay.cpp). */
static bool join_stays(const Layout *layout) {
    const u32 at = layout->offsets[GX_VA_TEX0], frame = skies_vi_frames();
    u32 slot = (u32)(((u64)(uintptr_t)joined.base * 0x9E3779B97F4A7C15ull) >> 49), highest = 0;
    u64 hash;
    for (u32 v = 0; v < pending.vertices; v++) {
        const u32 index = join_index(pending.data + v * layout->size, at);
        highest = index > highest ? index : highest;
    }
    hash = XXH3_64bits(joined.base, highest * join_stride + join_uv_size());
    for (u32 tries = 0; tries < 8; tries++, slot = (slot + 1) & (JOIN_STRIPS - 1)) {
        JoinStrip *strip = &join_strips[slot];
        const bool gone = strip->base == NULL || frame - strip->frame > JOIN_AWAY;
        if (strip->base == joined.base && !gone) {
            strip->changes |= strip->hash != hash;
            strip->hash = hash;
            strip->frame = frame;
            return !strip->changes;
        }
        if (gone) {
            *strip = (JoinStrip){.base = joined.base, .hash = hash, .frame = frame};
            return true;
        }
    }
    return false; /* no room to tell */
}

/* Whether every index of the open strip can be counted from the run's first array, and its coordinates stay. */
static bool join_reaches(const Layout *layout) {
    const u32 at = layout->offsets[GX_VA_TEX0];
    const size_t away = joined.strips == 0 ? 0 : (size_t)(joined.base - joined.first);
    if (descriptor[GX_VA_TEX0] != GX_INDEX16 || join_stride % JOIN_STEP != 0 || away % JOIN_STEP != 0 || joined.base == NULL ||
        (joined.strips != 0 && joined.base < joined.first)) {
        return false;
    }
    for (u32 v = 0; v < pending.vertices; v++) {
        if ((join_index(pending.data + v * layout->size, at) * join_stride + away) / JOIN_STEP > 0xFFFF) {
            return false;
        }
    }
    return join_stays(layout);
}

/* Whether a strip of this format may go on the end of the open one. */
static bool can_join(GXPrimitive primitive, GXVtxFmt format, u32 vertices) {
    const Layout *layout;

    if (!join_allowed() || !pending.open || recording || primitive != GX_TRIANGLESTRIP || pending.primitive != GX_TRIANGLESTRIP ||
        format != pending.format || format == GX_VTXFMT0 || pending.vertices < 3 || vertices < 3 ||
        joined.vertices + pending.vertices + vertices + 6 > JOIN_MOST || pending.posed != (skies_scene_posing != 0) ||
        !join_here() || skies_widescreen_2d()) {
        return false;
    }
    layout = layout_of(format);
    if (layout->size == 0 || skies_fifo_next == NULL || (u32)(skies_fifo_next - pending.data) != layout->size * pending.vertices ||
        descriptor[GX_VA_POS] != GX_DIRECT || layout->offsets[GX_VA_POS] != 0) {
        return false;
    }
    for (int attr = GX_VA_POS; attr <= GX_VA_TEX7; attr++) {
        if (layout->counts[attr] != 0 && attr != GX_VA_TEX0) {
            return false;
        }
    }
    if (layout->counts[GX_VA_TEX0] == 0) {
        return joined.next == NULL;
    }
    if (joined.base == NULL || joined.next == NULL || arrays[GX_VA_TEX0].stride == 0 ||
        joined.next <= joined.base || joined.next > joined.base + (size_t)pending.vertices * 24 + 8) {
        return false; /* not the next strip of the same list */
    }
    return join_reaches(layout);
}

/* A vertex of the open strip, its index counted in halfwords from the run's first array. */
static void join_copy(u8 *out, const u8 *vertex, const Layout *layout) {
    memcpy(out, vertex, layout->size);
    if (layout->counts[GX_VA_TEX0] != 0) {
        const u32 at = layout->offsets[GX_VA_TEX0];
        const u32 index = (join_index(vertex, at) * join_stride + (u32)(joined.base - joined.first)) / JOIN_STEP;
        out[at] = (u8)(index >> 8);
        out[at + 1] = (u8)index;
        joined.highest = index > joined.highest ? index : joined.highest;
    }
}

/* Puts the open strip on the end of the run. */
static void join_open(void) {
    const Layout *layout = layout_of(pending.format);
    const bool textured = layout->counts[GX_VA_TEX0] != 0;
    const u32 size = layout->size;
    const u32 repeats = joined.strips == 0 ? 0 : 2 + (joined.vertices & 1);
    const u32 need = joined.length + size * (pending.vertices + repeats);
    u8 *out;

    if (need > joined.capacity) {
        joined.capacity = need * 2;
        joined.data = realloc(joined.data, joined.capacity);
        if (joined.data == NULL) {
            skies_log(SKIES_LOG_FATAL, "skies::gx", "out of memory for a run of strips");
            skies_exit(1);
        }
    }
    if (joined.strips == 0) {
        joined.first = textured ? joined.base : NULL;
        joined.highest = 0;
    }
    out = joined.data + joined.length;
    if (repeats != 0) {
        memcpy(out, out - size, size);
        out += size;
        for (u32 i = 1; i < repeats; i++, out += size) {
            join_copy(out, pending.data, layout);
        }
    }
    for (u32 v = 0; v < pending.vertices; v++, out += size) {
        join_copy(out, pending.data + v * size, layout);
    }
    joined.length = need;
    joined.vertices += pending.vertices + repeats;
    joined.strips++;
}

/* Hands aurora the run. */
static void join_send(void) {
    skies_widescreen_clip(0);
    if (!pending.posed) {
        hold_draws();
        if (joined.first != NULL) {
            /* The elements lie a halfword apart, so the last one goes on past the stride. */
            skies_gx_join_set(joined.first, JOIN_STEP);
            set_array(GX_VA_TEX0, joined.highest * JOIN_STEP + join_uv_size());
        }
    }
    GXBegin(GX_TRIANGLESTRIP, pending.format, (u16)joined.vertices);
    GXParamData(joined.data, joined.length);
    GXEnd();
    joined.length = joined.vertices = joined.strips = 0;
}

/* The texture coordinates were set some other way: the next strip begins a run of its own. */
void skies_gx_join_forget(void) {
    skies_gx_end();
    joined.base = NULL;
}

/* fn_8024DA00 (src/sdk/gx_objects.c), before it sets an array. Returns 1 when the array is held: a strip is open, and the
 * next call tells whether the run goes on. */
int skies_gx_join_array(GXAttr attr, const void *base, u8 stride) {
    if (attr != GX_VA_TEX0) {
        return 0;
    }
    if (!pending.open || joined.next != NULL || stride == 0 || stride != join_stride || pending.primitive != GX_TRIANGLESTRIP ||
        !join_here()) {
        skies_gx_end();
        joined.base = base;
        join_stride = stride;
        return 0;
    }
    joined.next = base;
    return 1;
}

/* Whether a strip that none follows goes the same way, a run of one. An array's stride is in the shader (attribute fetches,
 * extern/aurora/lib/gx/shader.cpp), so with the game's own stride it would have another pipeline than the runs beside it, and aurora could
 * not merge the two: a picture by Sailors' Island changed its pipeline 360 times for 199 (Odin 2, 2027-01-01, 420df4ad). */
static bool join_alone(void) {
    const Layout *layout;
    if (!join_allowed() || recording || pending.primitive != GX_TRIANGLESTRIP || pending.format == GX_VTXFMT0 || pending.vertices < 3 ||
        !join_here() || skies_widescreen_2d() || joined.base == NULL) {
        return false;
    }
    layout = layout_of(pending.format);
    if (layout->size == 0 || skies_fifo_next == NULL || (u32)(skies_fifo_next - pending.data) != layout->size * pending.vertices ||
        descriptor[GX_VA_POS] != GX_DIRECT || layout->offsets[GX_VA_POS] != 0 || layout->counts[GX_VA_TEX0] == 0 ||
        arrays[GX_VA_TEX0].stride == 0) {
        return false;
    }
    for (int attr = GX_VA_POS; attr <= GX_VA_TEX7; attr++) {
        if (layout->counts[attr] != 0 && attr != GX_VA_TEX0) {
            return false;
        }
    }
    return join_reaches(layout);
}

/* Closes the open primitive: sets its arrays, then hands it to aurora. */
static void close_primitive(void) {
    int widened;

    if (!pending.open) {
        GXEnd();
        return;
    }
    if (joined.strips != 0 && layout_of(pending.format)->counts[GX_VA_TEX0] != 0 && !join_reaches(layout_of(pending.format))) {
        /* The last one goes by itself after all. */
        pending.open = false;
        join_send();
        skies_gx_join_set(joined.base, join_stride);
    } else if (joined.strips != 0 || join_alone()) {
        const u8 *const next = joined.next;
        join_open();
        pending.open = false;
        skies_fifo_next = NULL;
        skies_fifo_end = NULL;
        join_send();
        joined.next = NULL;
        joined.base = next != NULL ? next : joined.base;
        skies_gx_join_set(joined.base, join_stride);
        return;
    }
    pending.open = false;
    pending.length = pending.data != NULL ? (u32)(skies_fifo_next - pending.data) : 0;
    skies_fifo_next = NULL;
    skies_fifo_end = NULL;
    widened = widen_art() ? 1 : widen_2d();
    if (!recording) {
        /* 2D that does not fill the screen is cut to the centred 4:3 area, pinned 2D to
         * the centred HUD area (--hud-aspect). */
        skies_widescreen_clip(!skies_widescreen_2d() ? 0 : widened == 0 ? 1 : widened == 2 ? 2 : 0);
    }
    if (!pending.posed) {
        set_used_arrays();
    }
    GXBegin(pending.primitive, pending.format, pending.vertices);
    GXParamData(pending.data, pending.length); /* already in the FIFO's byte order */
    pending.length = 0;
    GXEnd();
    if (joined.next != NULL) {
        const u8 *const next = joined.next;
        joined.next = NULL;
        joined.base = next;
        skies_gx_join_set(next, join_stride);
    }
}

/* What would set the GPU's state, left out of a pose: a run of strips ends there in the draw itself, and must in its pose,
 * or aurora finds other shapes there and the pose goes unused. */
void skies_gx_pose_end(void) {
    if (pending.open) {
        close_primitive();
    }
}

/*
 * skies_gx_end: the start of every graphics call the game makes (port).
 * Game: none; the bridge's GX wrappers and the adapters here call it first.
 * In: none.
 * Out: none.
 * Side effects: closes the open primitive. Under the 2.0 scene path (SKIES_SCENE,
 *   src/features/graphics/scene.c, decision 0054), with flush=gx, the draws the scene holds
 *   are made here, before the call that follows: the scene's draws then keep their place
 *   among everything else the tick draws. Their last primitive is closed too, as this call
 *   would have closed it had they been drawn in place.
 * Confirmed: read from code.
 */
void skies_gx_end(void) {
    close_primitive();
    if (skies_scene_live != 0) {
        skies_scene_gx();
        close_primitive();
    }
}

/* The open primitive's buffer, grown to hold `count` more bytes. */
static void reserve(u32 count) {
    u32 length = pending.data != NULL ? (u32)(skies_fifo_next - pending.data) : 0;

    if (length + count > pending.capacity) {
        u32 capacity = pending.capacity ? pending.capacity * 2 : 0x10000;
        while (capacity < length + count) {
            capacity *= 2;
        }
        pending.data = realloc(pending.data, capacity);
        if (pending.data == NULL) {
            skies_log(SKIES_LOG_FATAL, "skies::gx", "out of memory for a primitive's vertices");
            skies_exit(1);
        }
        pending.capacity = capacity;
        skies_fifo_next = pending.data + length;
        skies_fifo_end = pending.data + capacity;
    }
}

/* The write-gather pipe. Retail units store vertex data straight to 0xCC008000; the
 * `wgpipe` transform (tools/port/transforms.py, decision 0004) turns each store into
 * a skies_fifo_* call, which writes an open primitive's bytes inline (skies_prelude.h).
 * These take the rest: a store when the buffer is full, which grows it, and a store
 * with no primitive open, which goes straight to aurora's FIFO. */
void skies_fifo_u8_slow(unsigned char value) {
    if (pending.open) {
        reserve(1);
        *skies_fifo_next++ = value;
    } else {
        GXParam1u8(value);
    }
}

void skies_fifo_u16_slow(unsigned short value) {
    if (pending.open) {
        reserve(2);
        skies_fifo_next[0] = (u8)(value >> 8);
        skies_fifo_next[1] = (u8)value;
        skies_fifo_next += 2;
    } else {
        GXParam1u16(value);
    }
}

void skies_fifo_u32_slow(unsigned int value) {
    if (pending.open) {
        reserve(4);
        skies_fifo_next[0] = (u8)(value >> 24);
        skies_fifo_next[1] = (u8)(value >> 16);
        skies_fifo_next[2] = (u8)(value >> 8);
        skies_fifo_next[3] = (u8)value;
        skies_fifo_next += 4;
    } else {
        GXParam1u32(value);
    }
}

/* GXSetCullMode. While an item is drawn posed half way it stays the game's: that draw is kept, not made
 * (aurora_replay_pose), and the walkers set one for nearly every strip. */
void fn_8024E6DC(GXCullMode mode) {
    if (skies_scene_posing != 0) {
        skies_gx_pose_end();
        return;
    }
    skies_gx_end();
    GXSetCullMode(mode);
}

/* GXBegin */
void fn_8024E478(GXPrimitive primitive, GXVtxFmt format, int vertices_wide) {
    u16 vertices = (u16)vertices_wide; /* skies: narrowed on entry, as on PowerPC (decision 0013) */
    primitives_begun++;
    if (can_join(primitive, format, vertices)) {
        join_open();
        if (joined.next != NULL) {
            joined.base = joined.next;
            joined.next = NULL;
        }
        pending.vertices = vertices;
        skies_fifo_next = pending.data;
        skies_fifo_end = pending.data + pending.capacity;
        return;
    }
    skies_gx_end();
    if (skies_scene_live != 0 && !recording) {
        skies_scene_other_draw(__builtin_return_address(0)); /* the scene path counts what it does not record */
    }
    skies_trace_2d_callers_begin(); /* the drawer's stack, for --trace-2d-callers */
    skies_cel_shade_draw();         /* the frame drew 3D, if under a perspective projection */
    if (skies_real_clouds_enabled()) {
        skies_real_clouds_begin(vertices, (int)format); /* a backdrop draws at the far plane */
    }
    pending.open = true;
    pending.primitive = primitive;
    pending.format = format;
    pending.vertices = vertices;
    pending.posed = skies_scene_posing != 0;
    pending.length = 0;
    skies_fifo_next = pending.data;
    skies_fifo_end = pending.data + pending.capacity;
}

/* Whether the game is recording a display list (the scene path leaves its draws in it). */
int skies_gx_recording(void) {
    return recording;
}

/* GXBeginDisplayList */
void fn_80251D80(void *list, u32 size) {
    skies_gx_end();
    if (skies_real_clouds_enabled()) {
        skies_real_clouds_recording(1); /* the modes it changes for a draw stay out of the list, and the list's in it */
    }
    forget_arrays();
    recording_size = size;
    recording = true;
    recording_list = find_recorded(list, true);
    recording_list->count = 0;
    if ((uintptr_t)list < recorded_lo) {
        recorded_lo = (uintptr_t)list;
    }
    if ((uintptr_t)list + size > recorded_hi) {
        recorded_hi = (uintptr_t)list + size;
    }
    skies_widescreen_record(1);
    skies_frame_rate_list_begin(list); /* --fps: the list draws as the task recording it */
    GXBeginDisplayList(list, size);
}

/* GXEndDisplayList */
u32 fn_80251E48(void) {
    u32 length;

    skies_gx_end();
    if (skies_real_clouds_enabled()) {
        skies_real_clouds_recording(0);
    }
    recording = false;
    recording_list = NULL;
    skies_widescreen_record(0);
    length = GXEndDisplayList();
    forget_arrays();
    if (length >= recording_size) {
        skies_log(SKIES_LOG_ERROR, "skies::gx", "a display list filled its %u-byte buffer; aurora dropped the rest",
                  recording_size);
    }
    return length;
}

/* GXCallDisplayList */
void fn_80251F1C(const void *list, u32 length) {
    skies_gx_end();
    if (skies_scene_live != 0 && !recording) {
        skies_scene_other_draw(__builtin_return_address(0));
    }
    if (!recording) {
        /* A list may load its own projection (disc models do), so whether it is 2D is
         * not known here: it is drawn under the game's scissor. */
        skies_widescreen_clip(0);
    }
    skies_cel_shade_draw();
    if (skies_real_clouds_enabled()) {
        skies_real_clouds_begin(0, -1);
    }
    set_list_arrays(list, length);
    if (recording && recording_list != NULL) {
        /* A list called inside a recording: the outer list reads its arrays too. */
        const RecordedList *inner = find_recorded(list, false);
        if (inner != NULL && inner != recording_list) {
            for (u32 i = 0; i < inner->count; i++) {
                if (inner->arrays[i].base != NULL) {
                    note_recorded_array(inner->arrays[i].base, inner->arrays[i].size);
                }
            }
        }
    } else {
        call_recorded_arrays(list);
    }
    {
        /* --fps: a list a task recorded this tick draws as that task (translucent lists are
         * called after the task pass). */
        void *outer = skies_frame_rate_list_call(list);
        GXCallDisplayList(list, length);
        skies_frame_rate_list_end(outer);
    }
}

/* GXLoadPosMtxImm: also remembered for widescreen (src/features/graphics/widescreen.c). */
void fn_80252100(const void *mtx, u32 id) {
    skies_gx_end();
    skies_widescreen_position(mtx, id);
    if (skies_facing_on) {
        skies_facing_matrix(mtx); /* photo mode: whether it was turned toward the camera */
    }
    GXLoadPosMtxImm(mtx, id);
}

/* GXSetCurrentMtx: also remembered for widescreen. */
void fn_802521A0(u32 id) {
    skies_gx_end();
    skies_widescreen_current(id);
    GXSetCurrentMtx(id);
}

/* GXSetScissor: widescreen sets the scissor again before the next draw (src/features/graphics/widescreen.c). */
void fn_802523B4(u32 left, u32 top, u32 width, u32 height) {
    skies_gx_end();
    GXSetScissor(left, top, width, height);
    skies_widescreen_scissor_set();
}

/* Save states (src/features/savestate): the vertex descriptor, formats and arrays, and the
 * display lists the game has recorded with the arrays each reads. */
void skies_state_gx_draw(SkiesState *state) {
    u32 count = 0;
    u32 i;
    skies_gx_end();
    for (i = 0; i < GX_VA_MAX_ATTR; i++) {
        /* The copies are the port's; both the run that saves and the one that loads make new ones. */
        arrays[i].set = 0;
        arrays[i].snapshot = NULL;
    }
    SKIES_STATE_VALUE(state, descriptor);
    SKIES_STATE_VALUE(state, formats);
    SKIES_STATE_VALUE(state, arrays);
    if (!skies_state_loading(state)) {
        for (i = 0; i < recorded_capacity; i++) {
            count += recorded_lists[i].list != NULL;
        }
        skies_state_local(state, "count", &count, sizeof(count));
        for (i = 0; i < recorded_capacity; i++) {
            if (recorded_lists[i].list != NULL) {
                skies_state_local(state, "recorded_lists[i].list", &recorded_lists[i].list, sizeof(recorded_lists[i].list));
                skies_state_local(state, "recorded_lists[i].count", &recorded_lists[i].count, sizeof(recorded_lists[i].count));
                skies_state_local(state, "list arrays", recorded_lists[i].arrays,
                                  recorded_lists[i].count * sizeof(ListArray));
            }
        }
        return;
    }
    forget_layouts();
    for (i = 0; i < recorded_capacity; i++) {
        free(recorded_lists[i].arrays);
        recorded_lists[i] = (RecordedList){0};
    }
    recorded_keys = 0;
    recorded_lo = UINTPTR_MAX;
    recorded_hi = 0;
    late_count = 0;
    if (late_bases != NULL) {
        memset(late_bases, 0, late_capacity * sizeof(*late_bases));
    }
    skies_state_local(state, "count", &count, sizeof(count));
    for (i = 0; i < count; i++) {
        const void *list;
        u32 list_count;
        ListArray *list_arrays;
        skies_state_local(state, "recorded_lists[i].list", &list, sizeof(list));
        skies_state_local(state, "recorded_lists[i].count", &list_count, sizeof(list_count));
        list_arrays = calloc(list_count != 0 ? list_count : 1, sizeof(*list_arrays));
        skies_state_local(state, "list arrays", list_arrays, list_count * sizeof(*list_arrays));
        recording_list = find_recorded(skies_state_pointer(state, list), true);
        for (u32 j = 0; j < list_count; j++) {
            note_recorded_array(skies_state_pointer(state, list_arrays[j].base), list_arrays[j].size);
        }
        free(list_arrays);
    }
}
