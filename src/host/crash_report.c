/*
 * Crash and stall reports on Windows (docs/windows.md, "When it crashes").
 *
 * A player's Windows build logs to a file (log.c), and a hard crash (an access
 * violation, a stack overflow, a panic in a library) ends the process without a line
 * there: the first report from a player (1.0.0, 2026-12-11) was a log that simply
 * stopped at the title's second model file. So on Windows:
 *
 * - An unhandled exception logs its code, the address it faulted at as module+offset,
 *   the address an access violation touched, and the faulting thread's stack, one
 *   module+offset per frame, then writes skies-eternal.dmp (a small minidump: threads,
 *   stacks, module list) beside the log. The offsets are relative to each module's
 *   image base, which `llvm-symbolizer --relative-address --obj=skies-eternal.exe`
 *   turns into functions with the release's .pdb beside the .exe. The exception then
 *   goes on to Windows Error Reporting as before.
 * - abort() (an assert, aurora's or the port's FATAL, std::terminate) logs the stack it
 *   was called from before the CRT ends the process.
 * - Either one also goes in a file of its own, skies-eternal-crash.txt in the same folder,
 *   whatever the log is: a program that runs the game may take its output, and then there
 *   is no log file (issue #5: on a PS5, through Playden, a crash left an empty .dmp and no
 *   log). Players post it, so it holds nothing of theirs: no folder, no user name and none
 *   of the log's other lines. It is written a line at a time, the plainest first and the
 *   .dmp last, so what stops the report halfway leaves the lines before it.
 * - A watchdog thread logs the game thread's stack when the game has not reached the end
 *   of a frame (VIWaitForRetrace) for 10 seconds, so a hang behind a black window says
 *   where it is; and for the first two minutes it logs a heartbeat every 10 seconds, so a
 *   black window that is still running frames says so.
 *
 * Android's are in crash_report_android.c. Elsewhere these do nothing: Linux and macOS runs have
 * a terminal or run.py's FATAL detection, and a debugger or the system's crash reporter for a stack.
 */
#include "platform.h"

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
/* After windows.h, which it needs. */
#include <dbghelp.h>

#include <io.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_stdinc.h>

#define MAX_FRAMES 48
#define STALL_SECONDS 10
#define HEARTBEAT_UNTIL_SECONDS 120

extern const char skies_version[]; /* generated/skies_version.c */

static char dump_path[1024];
static char report_path[1024];
static char system_name[96]; /* the Windows version, and Wine's where it runs the game */
static HANDLE report_file = INVALID_HANDLE_VALUE; /* skies-eternal-crash.txt, once there is a crash */
static HANDLE game_thread;
static DWORD game_thread_id;
static volatile LONG heartbeats;     /* ends of frames (VIWaitForRetrace) so far */
static volatile LONG crash_reported; /* the first crash reports; any later one doesn't */

enum { TO_LOG = 1, TO_FILE = 2 };

/* Writes straight to the log's handle: a crash may come while another thread holds the
 * C library's stream lock. The crash report's own file comes first, since where the log
 * goes is up to whatever runs the game. */
static void report_to(int where, const char *format, va_list args) {
    char line[512];
    int length;
    HANDLE out = GetStdHandle(STD_ERROR_HANDLE);
    DWORD written;

    length = vsnprintf(line, sizeof(line) - 1, format, args);
    if (length < 0) {
        return;
    }
    if (length > (int)sizeof(line) - 2) {
        length = (int)sizeof(line) - 2;
    }
    line[length++] = '\n';
    line[length] = '\0';
    if ((where & TO_FILE) != 0 && report_file != INVALID_HANDLE_VALUE) {
        WriteFile(report_file, line, (DWORD)length, &written, NULL);
    }
    if ((where & TO_LOG) == 0) {
        return;
    }
    if (out != NULL && out != INVALID_HANDLE_VALUE) {
        LARGE_INTEGER zero;
        zero.QuadPart = 0;
        /* A redirected stderr may be a file the C library also writes: its end. */
        SetFilePointerEx(out, zero, NULL, FILE_END);
        WriteFile(out, line, (DWORD)length, &written, NULL);
    }
    OutputDebugStringA(line);
}

static void report(const char *format, ...) {
    va_list args;
    va_start(args, format);
    report_to(TO_LOG | TO_FILE, format, args);
    va_end(args);
}

/* For a line with a path in it: the crash report's file is posted in public. */
static void report_log_only(const char *format, ...) {
    va_list args;
    va_start(args, format);
    report_to(TO_LOG, format, args);
    va_end(args);
}

static void report_file_only(const char *format, ...) {
    va_list args;
    va_start(args, format);
    report_to(TO_FILE, format, args);
    va_end(args);
}

/* Starts skies-eternal-crash.txt over the last crash's. */
static void open_report_file(void) {
    SYSTEMTIME now;

    if (report_path[0] == '\0') {
        return;
    }
    report_file = CreateFileA(report_path, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL,
                              NULL);
    GetSystemTime(&now);
    report_file_only("Skies Eternal crash report. It holds no names or folders from your computer.");
    report_file_only("Version %s, %s", skies_version, system_name);
    report_file_only("%04d-%02d-%02d %02d:%02d:%02d UTC", now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute,
                     now.wSecond);
}

/* "Windows 10.0.26100", and " on Wine 9.0" where that is what runs the game. Asked for at
 * the start, so a crash needn't. */
static void find_system_name(void) {
    typedef LONG(WINAPI * RtlGetVersionFunction)(OSVERSIONINFOW *);
    typedef const char *(CDECL * WineVersionFunction)(void);
    HMODULE ntdll = GetModuleHandleA("ntdll.dll");
    RtlGetVersionFunction get_version;
    WineVersionFunction wine_version;
    OSVERSIONINFOW version;

    snprintf(system_name, sizeof(system_name), "Windows");
    if (ntdll == NULL) {
        return;
    }
    memset(&version, 0, sizeof(version));
    version.dwOSVersionInfoSize = sizeof(version);
    get_version = (RtlGetVersionFunction)(void *)GetProcAddress(ntdll, "RtlGetVersion");
    if (get_version != NULL && get_version(&version) == 0) {
        snprintf(system_name, sizeof(system_name), "Windows %lu.%lu.%lu", (unsigned long)version.dwMajorVersion,
                 (unsigned long)version.dwMinorVersion, (unsigned long)version.dwBuildNumber);
    }
    wine_version = (WineVersionFunction)(void *)GetProcAddress(ntdll, "wine_get_version");
    if (wine_version != NULL) {
        size_t used = strlen(system_name);
        snprintf(system_name + used, sizeof(system_name) - used, " on Wine %.40s", wine_version());
    }
}

/* skies-eternal.sym beside the .exe (package.py writes it from the link's map): one
 * "RVA name" line per function, by RVA. Read on the first report that needs it, with
 * VirtualAlloc rather than the heap, whose lock a crashed thread may hold. */
static char *symbols;
static int symbols_tried;

static void load_symbols(void) {
    char path[MAX_PATH + 32];
    char *slash;
    HANDLE file;
    DWORD size;
    DWORD got = 0;

    if (symbols_tried) {
        return;
    }
    symbols_tried = 1;
    if (GetModuleFileNameA(NULL, path, MAX_PATH) == 0 || (slash = strrchr(path, '\\')) == NULL) {
        return;
    }
    strcpy(slash + 1, "skies-eternal.sym");
    file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return;
    }
    size = GetFileSize(file, NULL);
    if (size != INVALID_FILE_SIZE && size > 0) {
        symbols = VirtualAlloc(NULL, (SIZE_T)size + 1, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (symbols != NULL && (!ReadFile(file, symbols, size, &got, NULL) || got == 0)) {
            VirtualFree(symbols, 0, MEM_RELEASE);
            symbols = NULL;
        } else if (symbols != NULL) {
            symbols[got] = '\0';
        }
    }
    CloseHandle(file);
}

/* The function holding `rva` in the game's .exe: its name and the offset into it. */
static int symbol_for(DWORD64 rva, char *name, size_t size, DWORD64 *offset) {
    const char *line;
    const char *best = NULL;
    DWORD64 best_rva = 0;

    load_symbols();
    for (line = symbols; line != NULL && *line != '\0';) {
        char *end;
        DWORD64 start = _strtoui64(line, &end, 16);
        if (end == line || start > rva) {
            break;
        }
        best = end + 1;
        best_rva = start;
        line = strchr(end, '\n');
        line = line != NULL ? line + 1 : NULL;
    }
    if (best == NULL) {
        return 0;
    }
    {
        size_t length = strcspn(best, "\r\n");
        if (length >= size) {
            length = size - 1;
        }
        memcpy(name, best, length);
        name[length] = '\0';
    }
    *offset = rva - best_rva;
    return 1;
}

/* "module+0xoffset" for an address in a loaded image, or the bare address; in the game's
 * .exe, with the function's name when skies-eternal.sym is there. */
static void describe(DWORD64 address, char *text, size_t size) {
    HMODULE module = NULL;
    char path[MAX_PATH];
    const char *name;

    if (address != 0 &&
        GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCSTR)(ULONG_PTR)address, &module) &&
        GetModuleFileNameA(module, path, sizeof(path)) != 0) {
        char function[160];
        DWORD64 rva = address - (DWORD64)(ULONG_PTR)module;
        DWORD64 into = 0;
        name = strrchr(path, '\\');
        name = name != NULL ? name + 1 : path;
        if (module == GetModuleHandleA(NULL) && symbol_for(rva, function, sizeof(function), &into)) {
            snprintf(text, size, "%s+0x%llX %s+0x%llX", name, (unsigned long long)rva, function,
                     (unsigned long long)into);
        } else {
            snprintf(text, size, "%s+0x%llX", name, (unsigned long long)rva);
        }
    } else {
        snprintf(text, size, "0x%016llX", (unsigned long long)address);
    }
}

/* The return addresses of a thread's stack from its registers, by the unwind tables
 * every x64 image carries. Takes no lock the C library or the heap holds, so it can run
 * while the game thread is suspended. */
static int walk_stack(const CONTEXT *registers, DWORD64 *frames, int max_frames) {
    int count = 0;
#if defined(_M_X64) || defined(__x86_64__)
    CONTEXT context = *registers;

    while (count < max_frames && context.Rip != 0) {
        DWORD64 image_base = 0;
        PRUNTIME_FUNCTION function;

        frames[count++] = context.Rip;
        function = RtlLookupFunctionEntry(context.Rip, &image_base, NULL);
        if (function == NULL) {
            /* A leaf function, or a jump to an address with no code (a null or stale
             * function pointer): the return address is on top of the stack. */
            if (context.Rsp == 0 || IsBadReadPtr((const void *)(ULONG_PTR)context.Rsp, sizeof(DWORD64))) {
                break;
            }
            context.Rip = *(const DWORD64 *)(ULONG_PTR)context.Rsp;
            context.Rsp += sizeof(DWORD64);
        } else {
            PVOID handler_data = NULL;
            DWORD64 establisher = 0;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER, image_base, context.Rip, function, &context, &handler_data,
                             &establisher, NULL);
        }
    }
#else
    (void)registers;
    (void)frames;
    (void)max_frames;
#endif
    return count;
}

static void report_frames(const DWORD64 *frames, int count) {
    int i;

    if (count == 0) {
        report("  (no stack: this build walks x64 stacks only)");
    }
    for (i = 0; i < count; i++) {
        char where[MAX_PATH + 200];
        describe(frames[i], where, sizeof(where));
        report("  #%02d %s", i, where);
    }
}

static void report_stack(const CONTEXT *registers) {
    DWORD64 frames[MAX_FRAMES];
    report_frames(frames, walk_stack(registers, frames, MAX_FRAMES));
}

static const char *exception_name(DWORD code) {
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION: return "access violation";
    case EXCEPTION_STACK_OVERFLOW: return "stack overflow";
    case EXCEPTION_ILLEGAL_INSTRUCTION: return "illegal instruction";
    case EXCEPTION_INT_DIVIDE_BY_ZERO: return "integer divide by zero";
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED: return "array bounds exceeded";
    case EXCEPTION_DATATYPE_MISALIGNMENT: return "misaligned data";
    case EXCEPTION_IN_PAGE_ERROR: return "in-page error";
    case EXCEPTION_PRIV_INSTRUCTION: return "privileged instruction";
    case EXCEPTION_BREAKPOINT: return "breakpoint";
    case 0xC0000409: return "stack buffer overrun or fail-fast";
    case 0xE06D7363: return "C++ exception";
    default: return "exception";
    }
}

/* MiniDumpWriteDump, looked up so dbghelp is loaded only on a crash. */
typedef BOOL(WINAPI *MiniDumpWriteDumpFunction)(HANDLE, DWORD, HANDLE, MINIDUMP_TYPE,
                                                PMINIDUMP_EXCEPTION_INFORMATION,
                                                PMINIDUMP_USER_STREAM_INFORMATION, PMINIDUMP_CALLBACK_INFORMATION);

static void write_dump(EXCEPTION_POINTERS *info) {
    HMODULE dbghelp;
    MiniDumpWriteDumpFunction write;
    HANDLE file;
    MINIDUMP_EXCEPTION_INFORMATION exception;

    if (dump_path[0] == '\0') {
        return;
    }
    dbghelp = LoadLibraryA("dbghelp.dll");
    write = dbghelp != NULL ? (MiniDumpWriteDumpFunction)(void *)GetProcAddress(dbghelp, "MiniDumpWriteDump") : NULL;
    if (write == NULL) {
        return;
    }
    file = CreateFileA(dump_path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) {
        return;
    }
    /* The header packs this struct to 4 bytes; declaring it by hand put the pointer at
     * the wrong offset and no dump was written. */
    exception.ThreadId = GetCurrentThreadId();
    exception.ExceptionPointers = info;
    exception.ClientPointers = FALSE;
    if (write(GetCurrentProcess(), GetCurrentProcessId(), file,
              (MINIDUMP_TYPE)(MiniDumpNormal | MiniDumpWithUnloadedModules | MiniDumpWithThreadInfo), &exception,
              NULL, NULL)) {
        report_log_only("[ERROR: skies::crash] minidump written to %s", dump_path);
        report_file_only("minidump written");
    } else {
        report("[ERROR: skies::crash] no minidump: MiniDumpWriteDump failed (error %lu)", (unsigned long)GetLastError());
    }
    CloseHandle(file);
}

static LONG WINAPI unhandled_exception(EXCEPTION_POINTERS *info) {
    const EXCEPTION_RECORD *record = info->ExceptionRecord;
    char where[MAX_PATH + 200];

    if (InterlockedExchange(&crash_reported, 1) != 0) {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    open_report_file();
    /* The bare numbers first: finding the function's name reads files and tables. */
    report_file_only("exception 0x%08lX at 0x%016llX", (unsigned long)record->ExceptionCode,
                     (unsigned long long)(ULONG_PTR)record->ExceptionAddress);
    skies_console_crashed();
    describe((DWORD64)(ULONG_PTR)record->ExceptionAddress, where, sizeof(where));
    report("[FATAL: skies::crash] %s (0x%08lX) at %s on the %s thread, %ld frames in", exception_name(record->ExceptionCode),
           (unsigned long)record->ExceptionCode, where, GetCurrentThreadId() == game_thread_id ? "game" : "another",
           (long)heartbeats);
    if ((record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION || record->ExceptionCode == EXCEPTION_IN_PAGE_ERROR) &&
        record->NumberParameters >= 2) {
        static const char *const kinds[] = {"reading", "writing", "?", "?", "?", "?", "?", "?", "executing"};
        ULONG_PTR kind = record->ExceptionInformation[0];
        report("[FATAL: skies::crash] %s address 0x%016llX", kind < 9 ? kinds[kind] : "touching",
               (unsigned long long)record->ExceptionInformation[1]);
    }
    report("[FATAL: skies::crash] stack (module+offset; docs/windows.md, \"When it crashes\"):");
    report_stack(info->ContextRecord);
    write_dump(info);
    return EXCEPTION_CONTINUE_SEARCH;
}

static void abort_called(int sig) {
    CONTEXT context;

    (void)sig;
    if (InterlockedExchange(&crash_reported, 1) == 0) {
        open_report_file();
        skies_console_crashed();
        report("[FATAL: skies::crash] abort() on the %s thread, %ld frames in; stack:",
               GetCurrentThreadId() == game_thread_id ? "game" : "another", (long)heartbeats);
        RtlCaptureContext(&context);
        report_stack(&context);
    }
    /* Returning lets abort() end the process as it would have. */
}

/* The game thread's stack, from another thread: suspend it, read its registers and walk
 * its stack, resume it, and only then look up module names (the loader's lock) and
 * write the lines. */
static void report_game_thread(void) {
    CONTEXT context;
    DWORD64 frames[MAX_FRAMES];
    int count = 0;

    if (game_thread == NULL || SuspendThread(game_thread) == (DWORD)-1) {
        return;
    }
    memset(&context, 0, sizeof(context));
    context.ContextFlags = CONTEXT_FULL;
    if (GetThreadContext(game_thread, &context)) {
        count = walk_stack(&context, frames, MAX_FRAMES);
    }
    ResumeThread(game_thread);
    report_frames(frames, count);
}

static DWORD WINAPI watchdog(void *unused) {
    LONG last = -1;
    DWORD last_change = GetTickCount();
    DWORD started = last_change;
    DWORD next_heartbeat = started + STALL_SECONDS * 1000;
    int stalls_reported = 0;

    (void)unused;
    for (;;) {
        LONG now_beats;
        DWORD now;

        Sleep(1000);
        if (crash_reported) {
            continue;
        }
        now_beats = heartbeats;
        now = GetTickCount();
        if (now_beats != last) {
            last = now_beats;
            last_change = now;
            stalls_reported = 0;
        }
        if (now - started < HEARTBEAT_UNTIL_SECONDS * 1000 && (LONG)(now - next_heartbeat) >= 0) {
            report("[INFO: skies::crash] %lu s in: %ld frames so far", (unsigned long)((now - started) / 1000),
                   (long)now_beats);
            next_heartbeat += STALL_SECONDS * 1000;
        }
        /* Report a stall at 10 s, then at 30 s and 60 s if it goes on; then stay quiet. */
        if (stalls_reported < 3 && now - last_change >= (DWORD)(STALL_SECONDS * 1000 * (stalls_reported == 0 ? 1 : 3 * stalls_reported))) {
            report("[WARNING: skies::crash] the game thread has not finished a frame for %lu s (%ld frames so far); "
                   "it is at:",
                   (unsigned long)((now - last_change) / 1000), (long)now_beats);
            report_game_thread();
            stalls_reported++;
        }
    }
    return 0;
}

void skies_crash_watch_game(void);

/* SKIES_CRASH_TEST=crash, abort or stall: what the Build workflow's Windows job runs to
 * see each report reach the log (a stall, then a crash). */
static void run_test(const char *test) {
    if (test == NULL) {
        return;
    }
    if (strcmp(test, "stall") == 0) {
        skies_crash_watch_game();
        Sleep((STALL_SECONDS + 4) * 1000);
        test = "crash";
    }
    if (strcmp(test, "abort") == 0) {
        abort();
    }
    if (strcmp(test, "crash") == 0) {
        *(volatile int *)(ULONG_PTR)0x10 = 1;
    }
}

void skies_crash_log_handles(const char *path) {
    /* Append-only, so each write lands at the file's end whatever the C library's
     * streams on the same file have written. */
    HANDLE append = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                                OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (append != INVALID_HANDLE_VALUE) {
        SetStdHandle(STD_ERROR_HANDLE, append);
        SetStdHandle(STD_OUTPUT_HANDLE, append);
    }
}

void skies_crash_reports_install(void) {
    static int installed;
    ULONG guarantee = 64 * 1024;
    char *folder;

    SetUnhandledExceptionFilter(unhandled_exception);
    if (installed) {
        return; /* again after aurora started, in case a library replaced the filter */
    }
    installed = 1;
    /* Room for the report when the exception is a stack overflow. */
    SetThreadStackGuarantee(&guarantee);
    signal(SIGABRT, abort_called);
    find_system_name();
    folder = skies_kept_folder() != NULL ? SDL_strdup(skies_kept_folder())
                                         : SDL_GetPrefPath(NULL, "Skies Eternal");
    if (folder != NULL) {
        snprintf(dump_path, sizeof(dump_path), "%sskies-eternal.dmp", folder);
        snprintf(report_path, sizeof(report_path), "%sskies-eternal-crash.txt", folder);
        SDL_free(folder);
    }
    game_thread_id = GetCurrentThreadId();
    run_test(getenv("SKIES_CRASH_TEST"));
}

void skies_crash_watch_game(void) {
    HANDLE thread;

    if (game_thread != NULL) {
        return;
    }
    game_thread_id = GetCurrentThreadId();
    if (!DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(), &game_thread,
                         THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_QUERY_INFORMATION, FALSE, 0)) {
        game_thread = NULL;
        return;
    }
    thread = CreateThread(NULL, 64 * 1024, watchdog, NULL, 0, NULL);
    if (thread != NULL) {
        CloseHandle(thread);
    }
}

void skies_crash_heartbeat(void) { InterlockedIncrement(&heartbeats); }

#elif !defined(__ANDROID__)

void skies_crash_log_handles(const char *path) { (void)path; }

void skies_crash_reports_install(void) {}

void skies_crash_watch_game(void) {}

void skies_crash_heartbeat(void) {}

#endif
