/*
 * Crash reports on Android (docs/android.md, "The log and crash reports").
 *
 * A player's Android build logs to a file (log.c), and a crash in native code ended the
 * process without a line there: Android keeps the signal and the stack in its own system log,
 * which a player can only get out with a bug report of the whole device. So a fatal signal
 * here writes, to the log and to skies-eternal-crash.txt beside it:
 *
 * - the version and the library's build id, the signal, its code and address, the thread and
 *   how long the game had run;
 * - the registers, and the stack as module+offset, one frame a line. libmain.so's offsets are
 *   its own addresses, which `llvm-symbolizer --obj=libmain.so 0x...` turns into functions: the
 *   APK's library has its symbols, the build directory's its lines too;
 * - in the crash file, the end of the log from before the crash, since the log itself is gone
 *   after two more starts.
 *
 * The signal then goes on to whoever had it before (Android's own crash handler), so the
 * system's tombstone and "keeps stopping" dialog are as they were.
 *
 * The handler runs on the signal stack in a process that may hold any lock, so it only makes
 * system calls and formats numbers into its own buffers, writes a line at a time, and reads
 * memory through the kernel, which answers an error for a bad address instead of a second crash.
 * The stack is walked by frame pointers, which clang keeps on Android.
 *
 * The file is made to be posted: it holds no folder or file name of the player's, as the log
 * doesn't (log_private.h).
 */
#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE /* process_vm_readv, and the ucontext register names */
#endif
#include "platform.h"

/* SKIES_CRASH_REPORT_TEST: tests/host/crash_report_tests.c, on Linux. */
#if defined(__ANDROID__) || defined(SKIES_CRASH_REPORT_TEST)

#include <dlfcn.h>
#include <elf.h>
#include <fcntl.h>
#include <link.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>

#define MAX_FRAMES 64
#define LOG_TAIL (12 * 1024)

extern const char skies_version[]; /* generated/skies_version.c */

static char log_path[1024];
static char crash_path[1024];
static char build_id[41] = "unknown";
static uintptr_t own_base; /* this library's load bias, and its file's name in the maps */
static char own_name[64];
static time_t started;

static const int fatal_signals[] = {SIGSEGV, SIGBUS, SIGABRT, SIGILL, SIGFPE, SIGTRAP, SIGSYS};
#define SIGNALS (sizeof(fatal_signals) / sizeof(fatal_signals[0]))
static struct sigaction previous[SIGNALS];

static int reporting_thread; /* the first thread to crash, which reports */
static int reported;
static int crash_file = -1;

static void write_all(int file, const char *text, size_t length) {
    while (file >= 0 && length > 0) {
        ssize_t wrote = write(file, text, length);
        if (wrote <= 0) {
            return;
        }
        text += wrote;
        length -= (size_t)wrote;
    }
}

static void report(const char *format, ...) SKIES_PRINTF(1, 2);
static void report(const char *format, ...) {
    static char line[512];
    va_list args;
    int length;

    va_start(args, format);
    length = vsnprintf(line, sizeof(line) - 1, format, args);
    va_end(args);
    if (length < 0) {
        return;
    }
    if (length > (int)sizeof(line) - 2) {
        length = (int)sizeof(line) - 2;
    }
    line[length++] = '\n';
    write_all(crash_file, line, (size_t)length);
    write_all(STDERR_FILENO, line, (size_t)length); /* the log */
}

static const char *signal_name(int sig) {
    switch (sig) {
    case SIGSEGV: return "SIGSEGV, a bad memory address";
    case SIGBUS: return "SIGBUS, a bad memory access";
    case SIGABRT: return "SIGABRT, the program stopped itself: the log's last lines may say why";
    case SIGILL: return "SIGILL, a bad instruction";
    case SIGFPE: return "SIGFPE, bad arithmetic";
    case SIGTRAP: return "SIGTRAP, a failed check";
    case SIGSYS: return "SIGSYS, a system call Android refuses";
    default: return "a fatal signal";
    }
}

/* Two words of this process's memory, through the kernel. */
static int read_pair(uintptr_t at, uintptr_t pair[2]) {
    struct iovec to = {pair, 2 * sizeof(uintptr_t)};
    struct iovec from = {(void *)at, 2 * sizeof(uintptr_t)};
    return process_vm_readv(getpid(), &to, 1, &from, 1, 0) == (ssize_t)(2 * sizeof(uintptr_t));
}

/* A return address without the signature that Android's own libraries put in its top bits. */
static uintptr_t plain_address(uintptr_t address) {
#ifdef __aarch64__
    register uintptr_t x30 __asm__("x30") = address;
    __asm__("hint #7" : "+r"(x30)); /* xpaclri, nothing on a processor without signatures */
    return x30;
#else
    return address;
#endif
}

/* The call a return address came from. The address itself is after the call, and after one that
 * never returns (abort's) that is already the next function. */
static uintptr_t call_before(uintptr_t returns_to) {
#ifdef __aarch64__
    const uintptr_t call = 4;
#else
    const uintptr_t call = 1; /* somewhere inside it, which is enough to name the line */
#endif
    return returns_to > call ? returns_to - call : returns_to;
}

static int walk_stack(const ucontext_t *context, uintptr_t frames[MAX_FRAMES]) {
    int count = 0;
    uintptr_t frame;
#if defined(__aarch64__)
    frames[count++] = (uintptr_t)context->uc_mcontext.pc;
    /* Where the last call returns to: the caller, when a function that calls nothing crashed,
     * and elsewhere an address the next frame may repeat. */
    frames[count++] = call_before(plain_address((uintptr_t)context->uc_mcontext.regs[30]));
    frame = (uintptr_t)context->uc_mcontext.regs[29];
#elif defined(__x86_64__)
    frames[count++] = (uintptr_t)context->uc_mcontext.gregs[REG_RIP];
    frame = (uintptr_t)context->uc_mcontext.gregs[REG_RBP];
#else
#error "crash_report_android.c: no registers for this processor"
#endif
    while (count < MAX_FRAMES && frame != 0 && frame % sizeof(uintptr_t) == 0) {
        uintptr_t pair[2]; /* the caller's frame, and where it goes on */
        if (!read_pair(frame, pair) || pair[1] == 0) {
            break;
        }
        frames[count++] = call_before(plain_address(pair[1]));
        if (pair[0] <= frame) {
            break; /* the stack only goes up */
        }
        frame = pair[0];
    }
    return count;
}

static void report_registers(const ucontext_t *context) {
#if defined(__aarch64__)
    const unsigned long long *x = (const unsigned long long *)context->uc_mcontext.regs;
    for (int i = 0; i < 28; i += 4) {
        report("  x%-2d %016llx  x%-2d %016llx  x%-2d %016llx  x%-2d %016llx", i, x[i], i + 1, x[i + 1], i + 2,
               x[i + 2], i + 3, x[i + 3]);
    }
    report("  x28 %016llx  fp  %016llx  lr  %016llx  sp  %016llx", x[28], x[29], x[30],
           (unsigned long long)context->uc_mcontext.sp);
#else
    (void)context;
#endif
}

typedef struct {
    uintptr_t offset;
    char module[64];
} Place;

static uintptr_t hex(const char **at) {
    uintptr_t value = 0;
    for (;; (*at)++) {
        const char c = **at;
        if (c >= '0' && c <= '9') {
            value = value * 16 + (uintptr_t)(c - '0');
        } else if (c >= 'a' && c <= 'f') {
            value = value * 16 + (uintptr_t)(c - 'a' + 10);
        } else {
            return value;
        }
    }
}

/* One line of /proc/self/maps, "start-end perms offset device inode   path": the frames in it. */
static void place_frames(const char *line, const uintptr_t *frames, int count, Place *places) {
    const char *at = line;
    const char *name = "";
    uintptr_t start, end, offset;

    start = hex(&at);
    if (*at++ != '-') {
        return;
    }
    end = hex(&at);
    at = strchr(at + (*at != '\0'), ' ');
    if (at == NULL) {
        return;
    }
    at++;
    offset = hex(&at);
    for (const char *c = at; *c != '\0'; c++) {
        if (*c == '/' || *c == '[') {
            name = *c == '/' ? c + 1 : c; /* the file's name without its folders, or "[anon:...]" */
        }
    }
    for (int i = 0; i < count; i++) {
        if (frames[i] >= start && frames[i] < end) {
            const size_t length = strnlen(name, sizeof(places[i].module) - 1);
            memcpy(places[i].module, name, length);
            places[i].module[length] = '\0';
            places[i].offset = own_name[0] != '\0' && strcmp(places[i].module, own_name) == 0
                                   ? frames[i] - own_base
                                   : frames[i] - start + offset;
        }
    }
}

static void find_places(const uintptr_t *frames, int count, Place *places) {
    static char chunk[4096];
    static char line[512];
    size_t used = 0;
    ssize_t got;
    int maps = open("/proc/self/maps", O_RDONLY | O_CLOEXEC);

    if (maps < 0) {
        return;
    }
    while ((got = read(maps, chunk, sizeof(chunk))) > 0) {
        for (ssize_t i = 0; i < got; i++) {
            if (chunk[i] == '\n') {
                line[used] = '\0';
                place_frames(line, frames, count, places);
                used = 0;
            } else if (used < sizeof(line) - 1) {
                line[used++] = chunk[i];
            }
        }
    }
    close(maps);
}

/* The log's end from before the crash, whole lines, in the crash file only. */
static void copy_log_tail(int log, off_t end) {
    static char chunk[4096];
    off_t at = end > LOG_TAIL ? end - LOG_TAIL : 0;
    int whole = at == 0;

    while (at < end) {
        const off_t left = end - at;
        const ssize_t got = pread(log, chunk, left < (off_t)sizeof(chunk) ? (size_t)left : sizeof(chunk), at);
        const char *from = chunk;
        if (got <= 0) {
            return;
        }
        at += got;
        if (!whole) {
            from = memchr(chunk, '\n', (size_t)got);
            if (from == NULL) {
                continue;
            }
            from++;
            whole = 1;
        }
        write_all(crash_file, from, (size_t)(chunk + got - from));
    }
}

static void write_report(int sig, const siginfo_t *info, const ucontext_t *context) {
    static uintptr_t frames[MAX_FRAMES];
    static Place places[MAX_FRAMES];
    char thread[17] = "";
    struct stat log_now;
    off_t log_end = 0;
    int log = log_path[0] != '\0' ? open(log_path, O_RDONLY | O_CLOEXEC) : -1;
    int count;

    if (log >= 0 && fstat(log, &log_now) == 0) {
        log_end = log_now.st_size;
    }
    if (crash_path[0] != '\0') {
        crash_file = open(crash_path, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0660);
    }
    prctl(PR_GET_NAME, thread, 0, 0, 0);
    report("Skies Eternal crash report");
    report("Version %s, build %s", skies_version, build_id);
    report("Signal %d (%s), code %d", sig, signal_name(sig), info->si_code);
    if (sig == SIGSEGV || sig == SIGBUS || sig == SIGILL || sig == SIGFPE || sig == SIGTRAP) {
        report("Address %p", info->si_addr);
    }
    report("Thread \"%s\"%s, %lld s after the start", thread, gettid() == getpid() ? " (the app's first)" : "",
           (long long)(time(NULL) - started));
    count = walk_stack(context, frames);
    find_places(frames, count, places);
    report("Stack:");
    for (int i = 0; i < count; i++) {
        if (places[i].module[0] != '\0') {
            report("  #%02d %s+0x%llx", i, places[i].module, (unsigned long long)places[i].offset);
        } else {
            report("  #%02d %p", i, (void *)frames[i]);
        }
    }
    report("Registers:");
    report_registers(context);
    if (log >= 0) {
        static const char heading[] = "The log before it:\n";
        write_all(crash_file, heading, sizeof(heading) - 1);
        copy_log_tail(log, log_end);
        close(log);
    }
    if (crash_file >= 0) {
        close(crash_file);
        crash_file = -1;
    }
}

static void pass_on(int sig, siginfo_t *info, void *context) {
    const struct sigaction *to = NULL;
    for (size_t i = 0; i < SIGNALS; i++) {
        if (fatal_signals[i] == sig) {
            to = &previous[i];
        }
    }
    if (to != NULL && (to->sa_flags & SA_SIGINFO) != 0 && to->sa_sigaction != NULL) {
        to->sa_sigaction(sig, info, context);
    } else if (to != NULL && to->sa_handler != SIG_DFL && to->sa_handler != SIG_IGN) {
        to->sa_handler(sig);
    } else {
        /* A bad instruction or access comes again and ends the process; a signal that was sent
         * (abort's) has to be sent again. */
        signal(sig, SIG_DFL);
        if (info->si_code <= 0) {
            syscall(SYS_tgkill, getpid(), gettid(), sig);
        }
    }
}

static void crashed(int sig, siginfo_t *info, void *context) {
    int nobody = 0;
    const int self = gettid();
    if (__atomic_compare_exchange_n(&reporting_thread, &nobody, self, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
        write_report(sig, info, (const ucontext_t *)context);
        __atomic_store_n(&reported, 1, __ATOMIC_SEQ_CST);
    } else if (nobody != self) {
        /* Another thread is writing its report: this one's crash would end the process under it. */
        for (int i = 0; i < 200 && !__atomic_load_n(&reported, __ATOMIC_SEQ_CST); i++) {
            const struct timespec wait = {0, 10 * 1000 * 1000};
            nanosleep(&wait, NULL);
        }
    }
    pass_on(sig, info, context);
}

/* The library that holds this code: where it is loaded and its build id. */
static int find_own(struct dl_phdr_info *module, size_t size, void *unused) {
    const uintptr_t here = (uintptr_t)&find_own;
    int ours = 0;
    (void)size;
    (void)unused;

    for (int i = 0; i < module->dlpi_phnum; i++) {
        const ElfW(Phdr) *part = &module->dlpi_phdr[i];
        const uintptr_t start = module->dlpi_addr + part->p_vaddr;
        ours |= part->p_type == PT_LOAD && here >= start && here < start + part->p_memsz;
    }
    if (!ours) {
        return 0;
    }
    own_base = module->dlpi_addr;
    for (int i = 0; i < module->dlpi_phnum; i++) {
        const ElfW(Phdr) *part = &module->dlpi_phdr[i];
        const char *at = (const char *)(module->dlpi_addr + part->p_vaddr);
        const char *end = at + part->p_memsz;
        while (part->p_type == PT_NOTE && at + sizeof(ElfW(Nhdr)) <= end) {
            const ElfW(Nhdr) *note = (const ElfW(Nhdr) *)at;
            const char *name = at + sizeof(*note);
            const unsigned char *id = (const unsigned char *)name + ((note->n_namesz + 3u) & ~3u);
            if (note->n_type == NT_GNU_BUILD_ID && note->n_namesz == 4 && memcmp(name, "GNU", 4) == 0) {
                for (unsigned int k = 0; k < note->n_descsz && k < (sizeof(build_id) - 1) / 2; k++) {
                    snprintf(build_id + 2 * k, 3, "%02x", id[k]);
                }
                return 1;
            }
            at = (const char *)id + ((note->n_descsz + 3u) & ~3u);
        }
    }
    return 1;
}

void skies_crash_log_handles(const char *path) {
    const char *slash = strrchr(path, '/');
    snprintf(log_path, sizeof(log_path), "%s", path);
    snprintf(crash_path, sizeof(crash_path), "%.*sskies-eternal-crash.txt",
             slash != NULL ? (int)(slash + 1 - path) : 0, path);
}

/* Once: write_barrier.c takes SIGSEGV after this and passes on what isn't its own, so a second
 * time would have the two pass a crash to each other for ever. */
void skies_crash_reports_install(void) {
    static int installed;
    struct sigaction action;
    Dl_info own;

    if (installed) {
        return;
    }
    installed = 1;
    started = time(NULL);
    dl_iterate_phdr(find_own, NULL);
    if (dladdr((void *)&skies_crash_reports_install, &own) != 0 && own.dli_fname != NULL) {
        const char *slash = strrchr(own.dli_fname, '/');
        snprintf(own_name, sizeof(own_name), "%s", slash != NULL ? slash + 1 : own.dli_fname);
    }
    memset(&action, 0, sizeof(action));
    action.sa_sigaction = crashed;
    action.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&action.sa_mask);
    for (size_t i = 0; i < SIGNALS; i++) {
        sigaction(fatal_signals[i], &action, &previous[i]);
    }
}

void skies_crash_watch_game(void) {}

void skies_crash_heartbeat(void) {}

#endif
