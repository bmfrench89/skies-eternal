/*
 * The write barrier: page protection over the game memory aurora has been handed but not
 * yet read (docs/perf.md, "Decoder overlap").
 *
 * Aurora reads the game's arrays and textures in place when its FIFO processor reaches the
 * draws (SKIES_ARRAY_READ=drain: a frame's commands are read after the frame's end). To let
 * it read frame N while the game runs frame N+1, the memory frame N's commands point at must
 * keep frame N's bytes until aurora is done with them. The barrier write-protects those pages
 * at the frame's end; the first write to one of them in the next frame faults, waits for
 * aurora (the wait hook), lifts the protection and lets the write go ahead. A kernel write
 * (a disc read into the game's memory) does not fault but fails, so a writer the port knows
 * of calls skies_barrier_before_write first (skies_gx_memory_written does).
 *
 * src/host/vi.c ends a frame running faster than real time with aurora_end_frame_deferred and
 * arms the barrier over what the frame handed (skies_barrier_frame_end); aurora's frame hook
 * lifts it once aurora has read the frame. A fault on another thread (the mixer's) waits for
 * aurora too, but at most 50 ms; one on aurora's own FIFO thread, which would wait for itself,
 * or one that gives up lifts the barrier unguarded and is logged at the next frame end.
 *
 * SKIES_OVERLAP_PROBE=<file> runs the barrier beside the serial frame end without waiting:
 * it protects what each frame handed aurora once aurora has read it, records how far into
 * the next frame the game first writes there, and lifts one page per fault. Each frame's
 * line: frame, the game's time for the frame (us), the frame end's time (us, mostly the wait
 * for aurora), the first fault (us after the frame began, -1 for none), its kind (m: MEM1,
 * o: other memory, k: a kernel write the port lifted), the faults on the game thread and on
 * others, the runs and host pages protected, the bytes handed, and the time spent
 * protecting (us).
 */

#include "platform.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <pthread.h>
#include <signal.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#endif

extern unsigned char *skies_mem1_host;
extern unsigned char skies_retail_image[];
extern const uint32_t skies_retail_image_size;

#define MAX_RANGES (1u << 16)
#define MAX_RUNS 8192

typedef struct {
    uintptr_t begin; /* host page aligned */
    uintptr_t end;
} Run;

/* What the frame handed aurora, gathered by skies_barrier_note (game thread). */
static struct {
    uintptr_t begin;
    uintptr_t end;
} ranges[MAX_RANGES];
static uint32_t range_count;
static unsigned long long handed_bytes;
static unsigned long long unguarded_bytes; /* handed from the port's own memory, not protected */
static int ranges_overflowed;

/* The protected runs, sorted; read by the fault handler on any thread. */
static Run runs[MAX_RUNS];
static volatile uint32_t run_count;
static volatile int armed;
static uintptr_t page_size;
static uintptr_t page_mask;
static int mode; /* 0 off, 1 probe, 2 barrier */
static void (*wait_hook)(void);
static int (*read_hook)(void); /* whether aurora has read everything handed to it */
static int (*reader_hook)(void); /* whether the caller is aurora's FIFO thread */

/* Kernel writes in flight (a disc read aurora's worker makes into the game's memory), which a
 * frame end must not protect: the read would fail rather than fault. */
#define MAX_KERNEL_WRITES 32
static struct {
    uintptr_t begin;
    uintptr_t end;
} kernel_writes[MAX_KERNEL_WRITES];
static uint32_t kernel_write_count;
static volatile uint32_t lifts_elsewhere; /* barrier mode: lifted by a fault on another thread */
static uint32_t lifts_logged;
static unsigned long long barrier_waits;   /* barrier mode: faults the game thread waited at */
static unsigned long long barrier_frames;  /* frames armed */

/* Probe counters, written by the handler. */
static volatile long long first_fault_ns = -1;
static volatile char first_fault_kind = '-';
static volatile uint32_t faults_game;
static volatile uint32_t faults_other;
static long long frame_start_ns;
static long long frame_end_begin_ns;
static long long frame_end_ns_spent;
static uint32_t armed_runs;
static unsigned long long armed_pages;
static unsigned long long armed_bytes;
static unsigned long long armed_unguarded;
static long long arm_ns;
static uint32_t armed_frame;
static FILE *probe_file;

#if defined(_WIN32)
static DWORD game_thread;
static long long now_ns(void) {
    LARGE_INTEGER counter, frequency;
    QueryPerformanceCounter(&counter);
    QueryPerformanceFrequency(&frequency);
    return (long long)((double)counter.QuadPart * 1e9 / (double)frequency.QuadPart);
}
static int on_game_thread(void) { return GetCurrentThreadId() == game_thread; }
static int protect(uintptr_t begin, uintptr_t end, int writable) {
    DWORD old;
    return VirtualProtect((void *)begin, end - begin, writable ? PAGE_READWRITE : PAGE_READONLY, &old) != 0;
}
#else
static pthread_t game_thread;
static long long now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000000000ll + ts.tv_nsec;
}
static int on_game_thread(void) { return pthread_equal(pthread_self(), game_thread); }
static int protect(uintptr_t begin, uintptr_t end, int writable) {
    return mprotect((void *)begin, end - begin, writable ? PROT_READ | PROT_WRITE : PROT_READ) == 0;
}
#endif

static int mem1_page(uintptr_t address) {
    const uintptr_t mem1 = (uintptr_t)skies_mem1_host;
    return mem1 != 0 && address - mem1 < SKIES_MEM1_SIZE;
}

/* The run holding `address`, or -1. Safe in the fault handler: it only reads. */
static int find_run(uintptr_t address) {
    uint32_t low = 0, high = run_count;
    while (low < high) {
        const uint32_t mid = (low + high) / 2;
        if (address < runs[mid].begin) {
            high = mid;
        } else if (address >= runs[mid].end) {
            low = mid + 1;
        } else {
            return (int)mid;
        }
    }
    return -1;
}

static void lift_all(void) {
    for (uint32_t i = 0; i < run_count; i++) {
        protect(runs[i].begin, runs[i].end, 1);
    }
    armed = 0;
}

/* Another thread (the mixer's) waits for aurora too, but at most 50 ms: aurora's own thread
 * would wait for itself. Returns whether aurora finished reading. */
static int wait_elsewhere(void) {
    const long long until = now_ns() + 50000000ll;
    if (read_hook == NULL || (reader_hook != NULL && reader_hook())) {
        return 0;
    }
    while (!read_hook()) {
        if (now_ns() > until) {
            return 0;
        }
#if defined(_WIN32)
        Sleep(0);
#else
        {
            struct timespec pause = {0, 20000};
            nanosleep(&pause, NULL);
        }
#endif
    }
    return 1;
}

/* A fault at `address`. Returns 1 when it was the barrier's (the write may be retried). */
static int on_fault(uintptr_t address) {
    const int run = find_run(address);
    if (run < 0) {
        return 0;
    }
    if (mode == 1) {
        const uintptr_t page = address & ~page_mask;
        if (first_fault_ns < 0) {
            first_fault_ns = now_ns() - frame_start_ns;
            first_fault_kind = mem1_page(address) ? 'm' : 'o';
        }
        if (on_game_thread()) {
            faults_game++;
        } else {
            faults_other++;
        }
        protect(page, page + page_size, 1);
        return 1;
    }
    /* The barrier: the game thread waits for aurora; another thread (aurora's own, whose
     * draw-done callback may write a page that shares one with an array) only lifts. */
    if (armed) {
        if (on_game_thread()) {
            if (wait_hook != NULL) {
                wait_hook();
            }
            barrier_waits++;
        } else if (!wait_elsewhere()) {
            lifts_elsewhere++;
        }
        lift_all();
    }
    return 1;
}

#if defined(_WIN32)
static LONG CALLBACK barrier_fault(EXCEPTION_POINTERS *info) {
    const EXCEPTION_RECORD *record = info->ExceptionRecord;
    if (record->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || record->NumberParameters < 2 ||
        record->ExceptionInformation[0] != 1) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    return on_fault((uintptr_t)record->ExceptionInformation[1]) ? EXCEPTION_CONTINUE_EXECUTION
                                                                : EXCEPTION_CONTINUE_SEARCH;
}

static int install(void) {
    game_thread = GetCurrentThreadId();
    return AddVectoredExceptionHandler(1, barrier_fault) != NULL;
}
#else
static struct sigaction previous_segv;
static struct sigaction previous_bus;

static void barrier_fault(int sig, siginfo_t *info, void *context) {
    struct sigaction *previous;
    if (on_fault((uintptr_t)info->si_addr)) {
        return;
    }
    /* Not the barrier's: hand it to whoever had the signal before (the crash report). */
    previous = sig == SIGBUS ? &previous_bus : &previous_segv;
    if ((previous->sa_flags & SA_SIGINFO) != 0 && previous->sa_sigaction != NULL) {
        previous->sa_sigaction(sig, info, context);
    } else if (previous->sa_handler != SIG_IGN && previous->sa_handler != SIG_DFL && previous->sa_handler != NULL) {
        previous->sa_handler(sig);
    } else {
        signal(sig, SIG_DFL); /* crash as before, on the instruction's second try */
    }
}

static int install(void) {
    struct sigaction action;
    game_thread = pthread_self();
    memset(&action, 0, sizeof(action));
    action.sa_sigaction = barrier_fault;
    action.sa_flags = SA_SIGINFO | SA_NODEFER | SA_ONSTACK;
    sigemptyset(&action.sa_mask);
    return sigaction(SIGSEGV, &action, &previous_segv) == 0 && sigaction(SIGBUS, &action, &previous_bus) == 0;
}
#endif

static int ensure_installed(void) {
    static int state; /* 0 not tried, 1 installed, -1 failed */
    if (state == 0) {
#if defined(_WIN32)
        SYSTEM_INFO info;
        GetSystemInfo(&info);
        page_size = info.dwPageSize;
#else
        page_size = (uintptr_t)sysconf(_SC_PAGESIZE);
#endif
        page_mask = page_size - 1;
        state = install() ? 1 : -1;
        if (state < 0) {
            skies_log(SKIES_LOG_WARNING, "skies::barrier", "could not install the write barrier's fault handler");
        }
    }
    return state > 0;
}

int skies_barrier_probe_open(const char *path) {
    probe_file = fopen(path, "w");
    if (probe_file == NULL) {
        skies_log(SKIES_LOG_ERROR, "skies::barrier", "SKIES_OVERLAP_PROBE: cannot write %s", path);
        return 0;
    }
    if (!ensure_installed()) {
        fclose(probe_file);
        probe_file = NULL;
        return 0;
    }
    fprintf(probe_file, "# frame game_us end_us first_fault_us kind faults_game faults_other runs pages bytes arm_us unguarded_bytes\n");
    mode = 1;
    return 1;
}

int skies_barrier_active(void) { return mode != 0; }

void skies_barrier_set_wait_hook(void (*hook)(void)) { wait_hook = hook; }

/* skies_gx_hand: a range aurora will read. */
void skies_barrier_note(const void *data, size_t size) {
    uintptr_t begin, end;
    if (mode == 0 || data == NULL || size == 0) {
        return;
    }
    if (!mem1_page((uintptr_t)data) &&
        (uintptr_t)data - (uintptr_t)skies_retail_image >= (uintptr_t)skies_retail_image_size) {
        /* The port's own memory shares pages with its allocator and threads: not guarded. */
        unguarded_bytes += size;
        return;
    }
    if (range_count == MAX_RANGES) {
        ranges_overflowed = 1;
        return;
    }
    begin = (uintptr_t)data & ~page_mask;
    end = ((uintptr_t)data + size + page_mask) & ~page_mask;
    ranges[range_count].begin = begin;
    ranges[range_count].end = end;
    range_count++;
    handed_bytes += size;
}

static int range_order(const void *a, const void *b) {
    const uintptr_t x = *(const uintptr_t *)a;
    const uintptr_t y = *(const uintptr_t *)b;
    return x < y ? -1 : x > y;
}

/* Protects the pages noted since the last arm. */
static void arm(void) {
    const long long start = now_ns();
    uint32_t count = 0;
    armed_pages = 0;
    if (range_count != 0) {
        qsort(ranges, range_count, sizeof(ranges[0]), range_order);
        for (uint32_t i = 0; i < range_count; i++) {
            if (count != 0 && ranges[i].begin <= runs[count - 1].end) {
                if (ranges[i].end > runs[count - 1].end) {
                    runs[count - 1].end = ranges[i].end;
                }
                continue;
            }
            if (count == MAX_RUNS) {
                break;
            }
            runs[count].begin = ranges[i].begin;
            runs[count].end = ranges[i].end;
            count++;
        }
    }
    run_count = count;
    for (uint32_t i = 0; i < count; i++) {
        protect(runs[i].begin, runs[i].end, 0);
        armed_pages += (runs[i].end - runs[i].begin) / page_size;
    }
    armed_runs = count;
    armed_bytes = handed_bytes;
    armed_unguarded = unguarded_bytes;
    unguarded_bytes = 0;
    range_count = 0;
    handed_bytes = 0;
    armed = count != 0;
    arm_ns = now_ns() - start;
}

/* A writer the port knows of (a disc read, an ARAM copy) is about to write [data, data + size). */
void skies_barrier_before_write(const void *data, size_t size) {
    uintptr_t begin, end;
    if (mode == 2 && data != NULL && size != 0) {
        if (kernel_write_count < MAX_KERNEL_WRITES) {
            kernel_writes[kernel_write_count].begin = (uintptr_t)data;
            kernel_writes[kernel_write_count].end = (uintptr_t)data + size;
            kernel_write_count++;
        } else {
            ranges_overflowed = 1; /* untracked: the next frame end does not defer */
        }
    }
    if (!armed || data == NULL || size == 0) {
        return;
    }
    begin = (uintptr_t)data;
    end = begin + size;
    for (uint32_t i = 0; i < run_count; i++) {
        if (runs[i].begin < end && runs[i].end > begin) {
            if (mode == 1) {
                if (first_fault_ns < 0) {
                    first_fault_ns = now_ns() - frame_start_ns;
                    first_fault_kind = 'k';
                }
                protect(runs[i].begin, runs[i].end, 1);
                continue;
            }
            if (wait_hook != NULL) {
                wait_hook();
            }
            lift_all();
            return;
        }
    }
}

/* SKIES_OVERLAP_PROBE: the frame's end begins (end_tick_frame). */
void skies_barrier_probe_end_begin(void) {
    if (mode != 1) {
        return;
    }
    frame_end_begin_ns = now_ns();
}

/* SKIES_OVERLAP_PROBE: aurora has read the frame (aurora_end_frame returned): report the
 * frame the last arm covered, then protect what this frame handed. */
void skies_barrier_probe_end_done(unsigned int frame) {
    long long now;
    if (mode != 1) {
        return;
    }
    now = now_ns();
    if (armed_frame != 0 && probe_file != NULL) {
        fprintf(probe_file, "%u %lld %lld %lld %c %u %u %u %llu %llu %lld %llu\n", armed_frame,
                (frame_end_begin_ns - frame_start_ns) / 1000, frame_end_ns_spent / 1000,
                first_fault_ns < 0 ? -1 : first_fault_ns / 1000, first_fault_kind, faults_game, faults_other,
                armed_runs, armed_pages, armed_bytes, arm_ns / 1000, armed_unguarded);
        if ((armed_frame & 0xFF) == 0) {
            fflush(probe_file);
        }
    }
    lift_all();
    if (ranges_overflowed) {
        skies_log(SKIES_LOG_WARNING, "skies::barrier", "SKIES_OVERLAP_PROBE: more than %u ranges in a frame", MAX_RANGES);
        ranges_overflowed = 0;
    }
    frame_end_ns_spent = now - frame_end_begin_ns;
    first_fault_ns = -1;
    first_fault_kind = '-';
    faults_game = 0;
    faults_other = 0;
    arm();
    armed_frame = frame;
    frame_start_ns = now_ns();
}

/* The decoder-overlap barrier (src/host/vi.c). Returns 0 when it cannot run here. */
int skies_barrier_enable(void (*wait)(void), int (*read)(void), int (*reader)(void)) {
    if (mode == 1) {
        return 0; /* the probe measures the serial frame end */
    }
    if (!ensure_installed()) {
        return 0;
    }
    wait_hook = wait;
    read_hook = read;
    reader_hook = reader;
    mode = 2;
    return 1;
}

/* Whether the frame ending now may be read by aurora during the next one: no kernel write in
 * flight lands on a page it handed aurora (such a page could not be protected). */
int skies_barrier_can_defer(void) {
    if (mode != 2) {
        return 0;
    }
    if (ranges_overflowed) {
        return 0;
    }
    for (uint32_t k = 0; k < kernel_write_count; k++) {
        const uintptr_t begin = kernel_writes[k].begin & ~page_mask;
        const uintptr_t end = (kernel_writes[k].end + page_mask) & ~page_mask;
        for (uint32_t i = 0; i < range_count; i++) {
            if (ranges[i].begin < end && ranges[i].end > begin) {
                return 0;
            }
        }
    }
    return 1;
}

/* The frame's end: protects what it handed aurora when aurora reads it during the next frame
 * (deferred), else forgets it (aurora has read it). */
void skies_barrier_frame_end(int deferred) {
    if (mode != 2) {
        return;
    }
    if (lifts_elsewhere != lifts_logged) {
        if (lifts_logged < 16) {
            skies_log(SKIES_LOG_WARNING, "skies::barrier",
                      "a thread other than the game's wrote memory aurora had not read yet, without waiting for aurora "
                      "(%u times so far)",
                      lifts_elsewhere);
        }
        lifts_logged = lifts_elsewhere;
    }
    if (deferred) {
        lift_all(); /* a frame before that was never lifted (no hook ran) */
        arm();
        barrier_frames++;
    } else {
        range_count = 0;
        handed_bytes = 0;
        unguarded_bytes = 0;
        ranges_overflowed = 0;
    }
}

/* Aurora has read everything it was handed: nothing needs guarding. */
void skies_barrier_lift(void) {
    if (armed) {
        lift_all();
    }
}

/* A kernel write skies_barrier_before_write announced has finished. */
void skies_barrier_write_done(const void *data) {
    for (uint32_t k = 0; k < kernel_write_count; k++) {
        if (kernel_writes[k].begin == (uintptr_t)data) {
            kernel_writes[k] = kernel_writes[--kernel_write_count];
            return;
        }
    }
}

void skies_barrier_stats(unsigned long long *frames, unsigned long long *waits, unsigned int *elsewhere) {
    *frames = barrier_frames;
    *waits = barrier_waits;
    *elsewhere = lifts_elsewhere;
}
