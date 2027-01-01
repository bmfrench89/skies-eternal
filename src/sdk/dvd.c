/*
 * DVD file adapters (the bridge lists them because DVDFileInfo's size differs).
 *
 * The game keeps its file infos in GameCube-sized storage (0x3C bytes, often
 * inside its own structures) and reads fields at their retail offsets: the
 * command block's state (0x0C) and transferred size (0x20), and the file's start
 * (0x30) and length (0x34). Aurora's DVDFileInfo holds host pointers and is larger,
 * so each open file gets an aurora file info in a slot keyed by the game's
 * pointer, and the adapter mirrors those four fields into the game's storage.
 *
 * Aurora completes reads on its worker thread. The completion is queued as an
 * interrupt (src/host/interrupts.c), so the game's callback runs on the game
 * thread with interrupts disabled, as the DVD interrupt runs it on the console,
 * and the mirrored state changes at the same moment. Polling a file's status
 * delivers pending interrupts first, so the game's busy-wait loops progress.
 *
 * A read completes when the console's drive would have finished it, not when the
 * host has the bytes (decision 0015). The drive serves one read at a time. Between
 * reads it keeps streaming ahead into its buffer; a read that starts in what the
 * buffer holds takes the buffered part at the buffer's rate and waits for the rest
 * as the drive streams on, and any other read seeks first. Scripts are timed against
 * these loads; the attract movie waits on one, and with instant reads a later scene's
 * cue overtook the animation it was meant to follow.
 *
 * Under --fast the drive runs on the virtual clock (src/host/os.c), like
 * everything else. A completion is then delivered exactly when the clock passes its
 * due time: delivery waits for aurora's worker to have produced any read due by
 * then (skies_dvd_settle), and a poll that finds the drive busy moves the clock on to
 * the next due read (skies_fast_idle) rather than sleeping; with --retail-disc-polls,
 * only a spin does (the same place polling again at the same virtual time, outside an
 * interrupt handler; wait_busy), and a single poll is a question that leaves the clock
 * alone. A poll of the retrace count while a read is due
 * before the next field moves the clock on to it too (src/host/vi.c).
 */

#include "../features/savestate/save_state.h"
#include "bridge.h"
#include "platform.h"

#include <SDL3/SDL_atomic.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_timer.h>

#include <nod.h>

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#define MAX_FILES 64

/* Retail offsets in the game's DVDFileInfo. */
#define GAME_STATE 0x0C
#define GAME_TRANSFERRED 0x20
#define GAME_START 0x30
#define GAME_LENGTH 0x34
#define GAME_CALLBACK 0x38

typedef void (*GameCallback)(s32 result, void *file_info);

typedef struct FileSlot {
    void *game;
    DVDFileInfo info;
    s32 entry;      /* its entry number */
    u32 disc_start; /* where the file lies on the disc */
    GameCallback read_callback;
    GameCallback cancel_callback;
    s32 result;
    s32 state;
    OSTime due; /* when the drive finishes the read in flight */
    BOOL booked;              /* a read is in flight: issued and not yet delivered */
    int serial;               /* the read in flight's number, from read_serial */
    SDL_AtomicInt posted;     /* the last read whose completion aurora's worker has queued */
    u32 trace_offset;         /* --trace-dvd: the read in flight */
    u32 trace_length;
    void *read_address;       /* where the read in flight writes, for texture identity */
} FileSlot;

static FileSlot slots[MAX_FILES];
static int read_serial; /* counts the reads, so that a slot's are told apart */

/* Whether aurora's worker has queued the completion of the slot's read in flight. */
static BOOL read_posted(FileSlot *slot) { return SDL_GetAtomicInt(&slot->posted) == slot->serial; }

/* The drive (decision 0015). These are the figures Dolphin's DVDMath and
 * DVDInterface use, from hardware measurements. A GameCube disc holds 1459978240
 * bytes on a spiral from 24 mm to 38 mm, 0.74 um between turns, and spins at 28.5
 * turns a second; at that constant angular velocity it streams 2.1 MiB/s at the inner
 * edge and 3.325 MiB/s at the outer. A seek of under 1 mm takes 35 ms plus 50 s/m, a
 * longer one 75 ms plus 4.5 s/m, and then the drive waits for the block to come round.
 * Each command costs 600 us before any of that.
 *
 * The drive reads whole 32 KiB ECC blocks. After a read it keeps reading ahead into
 * a 1 MiB buffer, which then holds the read's last two blocks and the blocks after
 * them; it hands buffered blocks over at 32 MiB/s. A read that starts before the
 * buffer discards it. A block the buffer does not hold yet is read from the disc:
 * streamed if the head is there, after a seek otherwise. */
#define DISC_BYTES 1459978240.0
#define INNER_RADIUS 0.024
#define OUTER_RADIUS 0.038
#define TRACK_PITCH 0.00000074
#define TURNS_PER_SECOND 28.5
#define INNER_RATE (2.1 * 1024 * 1024)
#define OUTER_RATE (3.325 * 1024 * 1024)
#define COMMAND_SECONDS 0.0006
#define ECC_BLOCK 0x8000u
#define READ_AHEAD 0x100000u
#define KEPT_BEHIND (2 * ECC_BLOCK)
#define BUFFER_RATE (32.0 * 1024 * 1024)

static void deliver_read(void *context);

OSTime skies_os_get_time(void); /* src/host/os.c */

static OSTime drive_free; /* when the drive finishes the command in flight */
/* The read-ahead: from fill_start at fill_time, the drive streams into its buffer
 * until it holds everything up to ahead_end (by fill_end). The buffer starts 1 MiB
 * before ahead_end, and the head is where the buffered blocks end. ahead_end is 0
 * before the first read, with the head at the disc's start. */
static u32 fill_start;
static u32 ahead_end;
static OSTime fill_time;
static OSTime fill_end;
static s32 reads_in_flight;

static double disc_radius(double offset) {
    return sqrt(offset / DISC_BYTES * (OUTER_RADIUS * OUTER_RADIUS - INNER_RADIUS * INNER_RADIUS) +
                INNER_RADIUS * INNER_RADIUS);
}

/* Seconds to stream `length` bytes from `offset`, at the rate halfway through. */
static double stream_seconds(double offset, double length) {
    double radius = disc_radius(offset + length / 2);
    return length / ((radius - INNER_RADIUS) / (OUTER_RADIUS - INNER_RADIUS) * (OUTER_RATE - INNER_RATE) + INNER_RATE);
}

/* Seconds to move the head from `from` to `to` and wait, at `time` seconds, for the
 * block to come round under it. */
static double seek_seconds(u32 from, u32 to, double time) {
    double distance = fabs(disc_radius(from) - disc_radius(to));
    double seconds = distance < 0.001 ? 0.035 + distance * 50.0 : 0.075 + distance * 4.5;
    double angle = fmod(disc_radius(to) / TRACK_PITCH, 1.0);
    double turned = fmod((time + seconds) * TURNS_PER_SECOND, 1.0);
    return seconds + fmod(angle + 1.0 - turned, 1.0) / TURNS_PER_SECOND;
}

/* Where the buffered blocks end at `time`. */
static u32 buffered_end(OSTime time) {
    if (time >= fill_end) {
        return ahead_end;
    }
    if (time <= fill_time) {
        return fill_start;
    }
    return fill_start +
           ((u32)((double)(time - fill_time) / (double)(fill_end - fill_time) * (ahead_end - fill_start)) &
            ~(ECC_BLOCK - 1));
}

/* Books a read of `length` bytes at disc offset `offset` and returns when it ends. */
static OSTime book_read(u32 offset, u32 length) {
    OSTime now = skies_os_get_time();
    OSTime start = drive_free > now ? drive_free : now;
    u32 first = offset & ~(ECC_BLOCK - 1);
    u32 end = offset + length;
    u32 block = first;
    u32 head = 0;
    u32 held_from = 0, held_to = 0; /* the blocks the buffer holds now */
    BOOL seeked = FALSE;
    double seconds = COMMAND_SECONDS;

    if (ahead_end != 0) {
        held_from = ahead_end > READ_AHEAD ? ahead_end - READ_AHEAD : 0;
        held_to = buffered_end(start);
        head = held_to;
        if (first < held_from) {
            held_from = held_to = 0;
        }
    }
    do {
        u32 next = block + ECC_BLOCK;
        if (block >= held_from && block < held_to) {
            u32 from = offset > block ? offset : block;
            u32 to = end < next ? end : next;
            seconds += (to - from) / BUFFER_RATE;
        } else {
            if (block != head) {
                seconds += seek_seconds(head, block, (double)start / OS_TIMER_CLOCK + seconds);
                seeked = TRUE;
            } else {
                seconds += stream_seconds(block, ECC_BLOCK);
            }
            head = next;
        }
        block = next;
    } while (block < end);
    drive_free = start + (OSTime)(seconds * OS_TIMER_CLOCK);

    /* A read within the buffer's first two blocks leaves it as it is. Otherwise the
     * drive reads ahead from the end of this read (or of what it had buffered, if
     * that is further) once the read is done. */
    if (ahead_end == 0 || held_from == held_to || block - held_from > KEPT_BEHIND) {
        fill_start = block > held_to ? block : held_to;
        ahead_end = block + READ_AHEAD - KEPT_BEHIND;
        if (seeked && ahead_end < first + READ_AHEAD) {
            ahead_end = first + READ_AHEAD; /* the block before the first was never read */
        }
        fill_time = drive_free;
        fill_end = fill_time + (OSTime)(stream_seconds(fill_start, ahead_end - fill_start) * OS_TIMER_CLOCK);
    }
    return drive_free;
}

/* Where each file lies on the disc, by entry number. Aurora's file infos give every
 * file a start of 0, so the drive would take every file for the disc's first bytes:
 * two files read in turn would look like one, and no read would seek. */
static u32 *file_starts;
static s32 file_count;

static u32 get_be32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }

/* The disc is read through SDL, as aurora reads it (aurora_dvd_open), so a disc the
 * Android file picker gave as a content:// address opens here too (docs/android.md). */
static int64_t layout_read_at(void *io, uint64_t offset, void *out, size_t length) {
    size_t total = 0;
    if (offset > (uint64_t)INT64_MAX || SDL_SeekIO(io, (Sint64)offset, SDL_IO_SEEK_SET) < 0) {
        return -1;
    }
    while (total < length) {
        const size_t got = SDL_ReadIO(io, (u8 *)out + total, length - total);
        if (got == 0) {
            break;
        }
        total += got;
    }
    return (int64_t)total;
}

static int64_t layout_length(void *io) { return (int64_t)SDL_GetIOSize(io); }

static void layout_close(void *io) { SDL_CloseIO(io); }

static NodResult open_disc(const char *disc, struct NodHandle **handle) {
    SDL_IOStream *io = SDL_IOFromFile(disc, "rb");
    NodDiscStream stream;
    if (io == NULL) {
        return NOD_RESULT_ERR_IO;
    }
    stream.user_data = io;
    stream.read_at = layout_read_at;
    stream.stream_len = layout_length;
    stream.close = layout_close; /* nod closes it, whether or not the disc opens */
    return nod_disc_open_stream(&stream, NULL, handle);
}

void skies_dvd_load_layout(const char *disc) {
    struct NodHandle *handle = NULL;
    struct NodHandle *partition = NULL;
    NodPartitionMeta meta;
    const u8 *fst;
    s32 count, i;

    if (open_disc(disc, &handle) != NOD_RESULT_OK ||
        nod_disc_open_partition_kind(handle, NOD_PARTITION_KIND_DATA, NULL, &partition) != NOD_RESULT_OK ||
        nod_partition_meta(partition, &meta) != NOD_RESULT_OK || meta.raw_fst.data == NULL ||
        meta.raw_fst.size < 12) {
        skies_log(SKIES_LOG_WARNING, "skies::dvd", "no file system table; disc reads are timed as if every file "
                                                   "started at the disc's first byte");
        nod_free(partition);
        nod_free(handle);
        return;
    }
    /* fst.bin: 12-byte big-endian entries; the root's third word counts them, and
     * a file's second word is its disc offset (GameCube discs, unshifted). */
    fst = meta.raw_fst.data;
    count = (s32)get_be32(fst + 8);
    if ((u64)count * 12 > meta.raw_fst.size) {
        count = (s32)(meta.raw_fst.size / 12);
    }
    file_starts = calloc((size_t)count, sizeof(*file_starts));
    if (file_starts != NULL) {
        for (i = 0; i < count; i++) {
            if (fst[i * 12] == 0) {
                file_starts[i] = get_be32(fst + i * 12 + 4);
            }
        }
        file_count = count;
    }
    nod_free(partition);
    nod_free(handle);
}

static u32 file_start(s32 entry) { return entry >= 0 && entry < file_count ? file_starts[entry] : 0; }

static void put_u32(void *game, u32 offset, u32 value) { memcpy((u8 *)game + offset, &value, sizeof(value)); }

static FileSlot *find_slot(const void *game) {
    int i;
    if (game == NULL) {
        return NULL;
    }
    for (i = 0; i < MAX_FILES; i++) {
        if (slots[i].game == game) {
            return &slots[i];
        }
    }
    return NULL;
}

static FileSlot *open_slot(void *game) {
    FileSlot *slot = find_slot(game);
    int i;
    if (slot != NULL) {
        /* Reopened without a close: the game reuses the storage. */
        DVDClose(&slot->info);
        memset(slot, 0, sizeof(*slot));
        return slot;
    }
    for (i = 0; i < MAX_FILES; i++) {
        if (slots[i].game == NULL) {
            return &slots[i];
        }
    }
    skies_log(SKIES_LOG_FATAL, "skies::dvd", "more than %d files open at once", MAX_FILES);
    skies_exit(1);
}

static void set_state(FileSlot *slot, s32 state) {
    slot->state = state;
    put_u32(slot->game, GAME_STATE, (u32)state);
}

static BOOL finish_open(FileSlot *slot, void *game, BOOL opened, s32 entry) {
    if (!opened) {
        memset(slot, 0, sizeof(*slot));
        return FALSE;
    }
    slot->game = game;
    slot->entry = entry;
    slot->disc_start = file_start(entry);
    put_u32(game, GAME_CALLBACK, 0);
    put_u32(game, GAME_START, slot->info.startAddr);
    put_u32(game, GAME_LENGTH, slot->info.length);
    set_state(slot, DVD_STATE_END);
    return TRUE;
}

/* DVDFastOpen */
BOOL fn_8023A7A4(s32 entry, void *game) {
    FileSlot *slot = open_slot(game);
    return finish_open(slot, game, DVDFastOpen(entry, &slot->info), entry);
}

/* DVDOpen */
BOOL fn_8023A818(const char *name, void *game) {
    FileSlot *slot = open_slot(game);
    BOOL opened = DVDOpen(name, &slot->info);
    if (getenv("SKIES_DVD_TRACE") != NULL) {
        skies_log(SKIES_LOG_INFO, "skies::dvd", "frame %u, %.3f s: open %s", skies_vi_frames(),
                  (double)skies_os_get_time() / 40500000.0, name);
    }
    if (!opened) {
        skies_log(SKIES_LOG_WARNING, "skies::dvd", "DVDOpen(\"%s\") found no such file", name);
    }
    return finish_open(slot, game, opened, opened ? DVDConvertPathToEntrynum(name) : -1);
}

/* DVDClose */
BOOL fn_8023A8E0(void *game) {
    FileSlot *slot = find_slot(game);
    if (slot == NULL) {
        return FALSE;
    }
    reads_in_flight -= skies_interrupt_unpost_at(deliver_read, slot);
    DVDClose(&slot->info);
    memset(slot, 0, sizeof(*slot));
    return TRUE;
}

/* Runs on the game thread, from the interrupt queue. */
static void deliver_read(void *context) {
    FileSlot *slot = context;
    GameCallback callback = slot->read_callback;

    reads_in_flight--;
    slot->booked = FALSE;
    skies_trace_dvd("done", slot->trace_offset, slot->trace_length);
    skies_barrier_write_done(slot->read_address);
    skies_gx_memory_written(slot->read_address, slot->trace_length);
    if (slot->game == NULL) {
        return; /* closed before the read finished */
    }
    put_u32(slot->game, GAME_TRANSFERRED, (u32)DVDGetTransferredSize(&slot->info));
    set_state(slot, slot->result >= 0 ? DVD_STATE_END
                    : slot->result == DVD_RESULT_CANCELED ? DVD_STATE_CANCELED
                                                          : DVD_STATE_FATAL_ERROR);
    slot->read_callback = NULL;
    if (callback != NULL) {
        callback(slot->result, slot->game);
    }
}

/* Runs on aurora's DVD worker (or inline for a read that completes at once). Once the completion is
 * queued the game thread may deliver it and start the slot's next read before this is done with the
 * slot, so what it marks as queued is its own read, by number, and never over a later one's. */
static void read_done(s32 result, DVDFileInfo *info) {
    FileSlot *slot = (FileSlot *)((char *)info - offsetof(FileSlot, info));
    const int serial = slot->serial;
    slot->result = result;
    skies_interrupt_post_at(deliver_read, slot, slot->due);
    SDL_CompareAndSwapAtomicInt(&slot->posted, serial - 1, serial);
}

/* --fast: waits until aurora's worker has queued every read due by `now`, so its
 * completion runs when the virtual clock passes its due time however long the host
 * took to read it. Game thread, from interrupt delivery. */
void skies_dvd_settle(long long now) {
    int i;
    for (i = 0; i < MAX_FILES; i++) {
        while (slots[i].booked && slots[i].due <= now && !read_posted(&slots[i])) {
            SDL_DelayNS(10000);
        }
    }
}

/* When the next booked read ends, or -1 when none is in flight. */
static OSTime next_due(void) {
    OSTime due = -1;
    int i;
    for (i = 0; i < MAX_FILES; i++) {
        if (slots[i].booked && (due < 0 || slots[i].due < due)) {
            due = slots[i].due;
        }
    }
    return due;
}

long long skies_dvd_next_due(void) { return next_due(); }

/* The polls of a busy read seen at the current virtual time, by where they were made. */
#define POLL_SITES 8
static struct {
    void *site;
    unsigned long long time;
} poll_sites[POLL_SITES];
static unsigned int poll_site_next;

/* --fast: whether a poll from `site` is a spin: the same place polled at this virtual
 * time already. The game's own work takes no virtual time, so a loop that waits on the
 * drive polls again at the same time; a place that asks once a frame finds the clock
 * moved on by the frame's retraces. */
static BOOL poll_repeats(void *site) {
    unsigned long long now = skies_fast_time();
    unsigned int i;
    for (i = 0; i < POLL_SITES; i++) {
        if (poll_sites[i].site == site) {
            if (poll_sites[i].time == now) {
                return TRUE;
            }
            poll_sites[i].time = now;
            return FALSE;
        }
    }
    poll_sites[poll_site_next].site = site;
    poll_sites[poll_site_next].time = now;
    poll_site_next = (poll_site_next + 1) % POLL_SITES;
    return FALSE;
}

/*
 * wait_busy (port).
 * Game: none. What a poll of a busy read costs. A loader's busy-wait (DVDGetDriveStatus,
 *   DVDGetCommandBlockStatus) spins until the read ends; under --fast the game's work
 *   takes no virtual time, so the spin moves the virtual clock on (skies_fast_idle), and
 *   otherwise it gives the worker the core.
 * In: due, the virtual time the read ends; site, the return address of the poll (the
 *   place in the game that asked).
 * Out: none.
 * Side effects: under --fast, moves the clock on (to `due` or the next field boundary,
 *   whichever is first). Without --retail-disc-polls every poll does, as the port always
 *   has, so recordings made that way replay. With it, only a spin does: the same place
 *   polled already at this virtual time (poll_repeats), outside an interrupt handler. A
 *   first poll is a question, and on the console a question costs nothing. The game asks
 *   twice a frame (loader_cache_drive_status and disc_error_message_for_status, from the
 *   main loop) and MusyX's stream callback (audio_stream_transfer_callback, from the AI
 *   DMA interrupt, where no read can complete until it returns) asks every 5 ms. Each of
 *   those found a streamed song's refill read in flight about once a second and ran the
 *   clock on to the next field boundary, past the one the frame had reached: the tick
 *   took three to thirteen fields instead of two, and --pace showed each as a hitch (the
 *   staff roll of Endymion's session 44 juddered once a second). Retail plays those ticks
 *   in two fields.
 * Confirmed: the title screen's stream (refills of two 0x3140-byte reads every 30
 *   frames), port frames 500 to 6,000 against Dolphin frames 2,914 to 3,446, and the
 *   staff roll of session 44 replayed.
 */
static void wait_busy(OSTime due, void *site) {
    if (skies_retail_disc_polls() && skies_interrupt_delivering()) {
        return;
    }
    if (skies_fast()) {
        if (!skies_retail_disc_polls() || poll_repeats(site)) {
            skies_fast_idle(due);
        }
    } else {
        SDL_DelayNS(100000); /* give the worker the core */
    }
}

/*
 * fn_8023AB88: DVDReadAsyncPrio, the game's asynchronous disc read.
 *
 * Game: every file body and header the game reads from the disc goes through it (scene
 *   loads, battle data, streamed reads); when the completion arrives decides on which
 *   frame the loader moves on.
 * In: game, the game's DVDFileInfo (retail size; the slot's aurora object is kept aside);
 *   address, the destination; length; offset, from the file's start; callback; priority.
 * Out: TRUE when the read is queued; FALSE for a file that is not open or a refused read.
 * Side effects: marks the slot busy, zeroes the game's transferred count, books the read on
 *   the drive model (its completion, deliver_read, is posted at the booked time), traces
 *   "req" under --trace-dvd, starts aurora's read. Logs an error for an offset past the
 *   file's end, where retail's DVDReadAsync OSPanics (dvdfs.c line 742).
 * Confirmed: traced frame-exact in the port (lldb on this function and deliver_read) and in
 *   Dolphin (break_on_hit at 0x8023AB88 and cbForReadAsync 0x8023AC48) for the Antonio
 *   intro: latencies agree within a frame, the turnaround differs
 *   (the development notes, PR #46 and PR #65; the development notes "Trace
 *   disc reads in both to time loads").
 */
BOOL fn_8023AB88(void *game, void *address, s32 length, s32 offset, GameCallback callback, s32 priority) {
    FileSlot *slot = find_slot(game);
    if (slot == NULL) {
        skies_log(SKIES_LOG_ERROR, "skies::dvd", "read from a file that is not open (%p)", game);
        return FALSE;
    }
    if (offset < 0 || (u32)offset > slot->info.length) {
        /* Retail's DVDReadAsync stops the game here (OSPanic, dvdfs.c line 742); Dolphin
         * showed it in the Tenkou Spellship intro. Logged so a port run shows the same. */
        skies_log(SKIES_LOG_ERROR, "skies::dvd", "read at 0x%X past the end of a 0x%X-byte file (disc 0x%X)",
                  (u32)offset, slot->info.length, slot->disc_start);
    }
    slot->read_callback = callback;
    set_state(slot, DVD_STATE_BUSY);
    put_u32(game, GAME_TRANSFERRED, 0);
    slot->due = book_read(slot->disc_start + (u32)offset, (u32)length);
    slot->trace_offset = slot->disc_start + (u32)offset;
    slot->trace_length = (u32)length;
    slot->read_address = address;
    skies_barrier_before_write(address, (u32)length); /* the host's read does not fault: it fails */
    skies_gx_memory_written(address, (u32)length);
    skies_trace_dvd("req", slot->trace_offset, slot->trace_length);
    reads_in_flight++;
    slot->booked = TRUE;
    slot->serial = ++read_serial;
    SDL_SetAtomicInt(&slot->posted, slot->serial - 1);
    if (!DVDReadAsyncPrio(&slot->info, address, length, offset, read_done, priority)) {
        skies_barrier_write_done(address);
        reads_in_flight--;
        slot->booked = FALSE;
        set_state(slot, DVD_STATE_FATAL_ERROR);
        slot->read_callback = NULL;
        return FALSE;
    }
    return TRUE;
}

/* DVDGetTransferredSize */
s32 fn_8023AC78(void *game) {
    FileSlot *slot = find_slot(game);
    return slot != NULL ? DVDGetTransferredSize(&slot->info) : 0;
}

/* DVDGetDriveStatus, reached through the prelude's rename: delivers pending
 * interrupts, so a loop that polls the drive lets its reads complete. */
s32 skies_dvd_get_drive_status(void) {
    s32 status;

    skies_interrupt_poll();
    status = reads_in_flight > 0 ? DVD_STATE_BUSY : DVDGetDriveStatus();
    if (skies_fast() && reads_in_flight == 0 && (status == DVD_STATE_BUSY || status == DVD_STATE_WAITING)) {
        /* Aurora's worker retires a read a moment after queuing its completion; the
         * game's drive is idle once every booked read has been delivered. */
        status = DVD_STATE_END;
    }
    if (status == DVD_STATE_BUSY) {
        wait_busy(next_due(), __builtin_return_address(0));
    }
    return status;
}

/* DVDGetCommandBlockStatus. The game passes a file info's command block, which is
 * at its start. */
s32 fn_8023CD10(void *block) {
    FileSlot *slot = find_slot(block);
    if (slot == NULL) {
        return DVD_STATE_END;
    }
    skies_interrupt_poll();
    if (slot->state == DVD_STATE_BUSY) {
        wait_busy(slot->booked ? slot->due : next_due(), __builtin_return_address(0));
    }
    return slot->state;
}

/* A canceled read whose bytes already arrived ends now, reported canceled, as the
 * console reports a read it stops. */
static void cancel_booked(FileSlot *slot) {
    if (skies_interrupt_unpost_at(deliver_read, slot) != 0) {
        slot->result = DVD_RESULT_CANCELED;
        skies_interrupt_post_at(deliver_read, slot, 0);
    }
}

static void deliver_cancel(void *context) {
    FileSlot *slot = context;
    GameCallback callback = slot->cancel_callback;
    slot->cancel_callback = NULL;
    if (slot->game != NULL && callback != NULL) {
        callback(DVD_RESULT_GOOD, slot->game);
    }
}

/* DVDCancelAsync. Aurora's DVDCancel waits for the worker to drop the read; the
 * read's own callback then reports it canceled. */
BOOL fn_8023CE18(void *block, GameCallback callback) {
    FileSlot *slot = find_slot(block);
    if (slot == NULL) {
        return FALSE;
    }
    DVDCancel(&slot->info.cb);
    cancel_booked(slot);
    if (slot->state == DVD_STATE_BUSY) {
        set_state(slot, DVD_STATE_CANCELED);
    }
    slot->cancel_callback = callback;
    skies_interrupt_post(deliver_cancel, slot);
    return TRUE;
}

/* DVDCancel */
s32 fn_8023D088(void *block) {
    FileSlot *slot = find_slot(block);
    if (slot == NULL) {
        return -1;
    }
    DVDCancel(&slot->info.cb);
    cancel_booked(slot);
    if (slot->state == DVD_STATE_BUSY) {
        set_state(slot, DVD_STATE_CANCELED);
    }
    return 0;
}

/* Save states (src/features/savestate). A read under way has its bytes in memory once aurora's
 * worker has posted it; when the game hears of it stays as booked. */
void skies_state_settle_dvd(void) {
    int i;
    for (i = 0; i < MAX_FILES; i++) {
        while (slots[i].booked && !read_posted(&slots[i])) {
            SDL_DelayNS(10000);
        }
    }
}

/* The open files (opened again by entry number) and the drive. */
void skies_state_dvd(SkiesState *state) {
    int i;
    if (skies_state_loading(state)) {
        for (i = 0; i < MAX_FILES; i++) {
            if (slots[i].game != NULL) {
                DVDClose(&slots[i].info);
            }
        }
    }
    SKIES_STATE_VALUE(state, slots);
    if (skies_state_loading(state)) {
        for (i = 0; i < MAX_FILES; i++) {
            FileSlot *slot = &slots[i];
            const DVDFileInfo saved = slot->info;
            memset(&slot->info, 0, sizeof(slot->info));
            if (slot->game == NULL) {
                continue;
            }
            if (!DVDFastOpen(slot->entry, &slot->info)) {
                skies_state_fail(state, "a file the state had open is not on this disc");
                return;
            }
            slot->info.cb.transferredSize = saved.cb.transferredSize;
        }
    }
    SKIES_STATE_VALUE(state, drive_free);
    SKIES_STATE_VALUE(state, fill_start);
    SKIES_STATE_VALUE(state, ahead_end);
    SKIES_STATE_VALUE(state, fill_time);
    SKIES_STATE_VALUE(state, fill_end);
    SKIES_STATE_VALUE(state, reads_in_flight);
    SKIES_STATE_VALUE(state, poll_sites);
    SKIES_STATE_VALUE(state, poll_site_next);
}
