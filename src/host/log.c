#include "platform.h"
#include "log_private.h"

#include <aurora/aurora.h>
#include <aurora/dvd.h>

#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_messagebox.h>
#include <SDL3/SDL_mutex.h>
#include <SDL3/SDL_thread.h>
#include <SDL3/SDL_video.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#ifdef _WIN32
#include <io.h>
#define isatty _isatty
#define fileno _fileno
#define write _write
#else
#include <unistd.h>
#endif

#ifdef __ANDROID__
#include <android/log.h>
#endif

#ifdef __APPLE__
/* The Objective-C runtime's entry points, declared here because <objc/objc.h>
 * conflicts with the decomp's BOOL. */
extern void *objc_getClass(const char *name);
extern void *sel_registerName(const char *name);
extern void objc_msgSend(void);
#endif

static int background;

static const char *const level_names[] = {"DEBUG", "INFO", "WARNING", "ERROR", "FATAL"};

/*
 * The console. A write to a terminal blocks while the terminal isn't reading (Terminal
 * busy drawing, a selection, a paused scrollback), and the game thread once waited 30
 * seconds in one on the save screen, which logs an error for every empty card slot
 * (the development notes). So the game thread only queues lines, and a writer thread
 * writes them. When the queue is full, lines are dropped and counted rather than
 * waited for. A fatal line, and the end of the session, wait for the queue to drain.
 * Only a terminal gets the queue; a file or a pipe is written on the game thread.
 */
#define CONSOLE_QUEUE (1 << 20)

static SDL_Mutex *console_lock;
static SDL_Condition *console_ready;
static SDL_Condition *console_drained;
static char console_queue[CONSOLE_QUEUE]; /* records: a stream byte ('1' or '2'), the line, '\0' */
static size_t console_used;
static unsigned long console_dropped;
static int console_writing;
static SDL_Thread *console_thread;
static SDL_InitState console_init;

static void console_put(const char *records, size_t size) {
    for (size_t at = 0; at < size;) {
        const char *line = records + at + 1;
        fputs(line, records[at] == '2' ? stderr : stdout);
        at += strlen(line) + 2;
    }
    fflush(stdout);
    fflush(stderr);
}

static int SDLCALL console_main(void *unused) {
    static char batch[CONSOLE_QUEUE];
    (void)unused;

    for (;;) {
        size_t size;
        unsigned long dropped;

        SDL_LockMutex(console_lock);
        while (console_used == 0 && console_dropped == 0) {
            SDL_BroadcastCondition(console_drained);
            SDL_WaitCondition(console_ready, console_lock);
        }
        size = console_used;
        dropped = console_dropped;
        memcpy(batch, console_queue, size);
        console_used = 0;
        console_dropped = 0;
        console_writing = 1;
        SDL_UnlockMutex(console_lock);

        console_put(batch, size);
        if (dropped != 0) {
            fprintf(stderr, "[WARNING: skies::log] %lu log lines dropped: the console was not keeping up\n", dropped);
            fflush(stderr);
        }

        SDL_LockMutex(console_lock);
        console_writing = 0;
        SDL_UnlockMutex(console_lock);
    }
    return 0;
}

static void console_flush_at_exit(void) {
    skies_console_flush();
}

/* A crash would lose the lines still queued, often the ones that explain it: writes them
 * out as they are, without the lock another thread may hold. */
void skies_console_crashed(void) {
    if (console_thread == NULL) {
        return;
    }
    for (size_t at = 0; at < console_used;) {
        const char *line = console_queue + at + 1;
        size_t length = strlen(line);
        int out = fileno(console_queue[at] == '2' ? stderr : stdout);
        if (out >= 0) { /* a Windows program may have only one of them */
            write(out, line, (unsigned)length);
        }
        at += length + 2;
    }
}

#ifndef _WIN32
/* A fatal signal writes them before the default action runs. */
static void console_crash(int sig) {
    skies_console_crashed();
    signal(sig, SIG_DFL);
    raise(sig);
}
#endif

static int console_start(void) {
    if (SDL_ShouldInit(&console_init)) {
        /* Files and pipes from scripts (run.py) keep writing on the game thread, so a
         * crash loses nothing and the order with other output stays exact; only a
         * terminal, which can stop reading, gets the writer thread. */
        if (isatty(fileno(stdout)) || isatty(fileno(stderr))) {
            console_lock = SDL_CreateMutex();
            console_ready = SDL_CreateCondition();
            console_drained = SDL_CreateCondition();
            if (console_lock != NULL && console_ready != NULL && console_drained != NULL) {
                console_thread = SDL_CreateThread(console_main, "skies console", NULL);
            }
        }
        if (console_thread != NULL) {
#ifndef _WIN32
            static const int fatal_signals[] = {SIGSEGV, SIGABRT, SIGILL, SIGFPE
#ifdef SIGBUS
                                                ,
                                                SIGBUS
#endif
            };
            for (size_t i = 0; i < sizeof(fatal_signals) / sizeof(fatal_signals[0]); i++) {
                if (fatal_signals[i] == SIGFPE && skies_divide_by_zero_installed()) {
                    continue; /* src/host/divide.c handles it, and restores the default to crash */
                }
                signal(fatal_signals[i], console_crash);
            }
#endif
            /* On Windows the crash reports (crash_report.c) write them. A handler for SIGSEGV
             * there would take the crash from them: the C library then ends the process and
             * the exception is never "unhandled". A character device such as NUL counts as a
             * terminal, so this isn't only for a console. */
            atexit(console_flush_at_exit);
        }
        SDL_SetInitialized(&console_init, console_thread != NULL);
    }
    return console_thread != NULL;
}

void skies_console_write(int to_stderr, const char *line) {
    size_t length;
#ifdef __ANDROID__
    char shared[2300]; /* the file is made to be sent to someone (docs/android.md) */
    skies_log_private(shared, sizeof(shared), line);
    line = shared;
#endif
    length = strlen(line);

    if (!console_start()) {
        FILE *out = to_stderr ? stderr : stdout;
        fputs(line, out);
        fflush(out);
        return;
    }
    SDL_LockMutex(console_lock);
    if (console_used + length + 2 > CONSOLE_QUEUE) {
        console_dropped++;
    } else {
        console_queue[console_used] = to_stderr ? '2' : '1';
        memcpy(console_queue + console_used + 1, line, length + 1);
        console_used += length + 2;
    }
    SDL_SignalCondition(console_ready);
    SDL_UnlockMutex(console_lock);
}

void skies_console_flush(void) {
    if (console_thread == NULL) {
        return;
    }
    SDL_LockMutex(console_lock);
    /* Bounded, so a console that never reads can't keep the session from ending. */
    for (int tries = 0; tries < 20 && (console_used != 0 || console_dropped != 0 || console_writing); tries++) {
        SDL_SignalCondition(console_ready);
        SDL_WaitConditionTimeout(console_drained, console_lock, 100);
    }
    SDL_UnlockMutex(console_lock);
}

/*
 * skies_vlog (port; the log).
 * Game: none.
 * In: the line's level, its module (the Android log's tag) and a printf format.
 * Out: none.
 * Side effects: writes "[LEVEL: module] message" to the console (stderr from ERROR up);
 *   on Android also to the system log at the level's priority. With SKIES_LOG_AS_ERROR set
 *   (Android only), every line goes to the system log at error priority, its own level
 *   first in brackets ("[INFO] ..."): the AYN Odin 3 Portal's firmware keeps only error and
 *   fatal lines from apps, so the Android test pass (docs/android-perf-pass.md) asks for this
 *   there to read the game's info lines.
 * Confirmed: every port run; SKIES_LOG_AS_ERROR not yet seen on a device.
 */
void skies_vlog(SkiesLogLevel level, const char *module, const char *format, va_list args) {
    char message[2048];
    char line[2200];

    vsnprintf(message, sizeof(message), format, args);
    snprintf(line, sizeof(line), "[%s: %s] %s\n", level_names[level], module, message);
    skies_console_write(level >= SKIES_LOG_ERROR, line);
#ifdef __ANDROID__
    {
        static const int priorities[] = {ANDROID_LOG_DEBUG, ANDROID_LOG_INFO, ANDROID_LOG_WARN, ANDROID_LOG_ERROR,
                                         ANDROID_LOG_FATAL};
        static int as_error = -1;
        if (as_error < 0) {
            as_error = getenv("SKIES_LOG_AS_ERROR") != NULL;
        }
        if (as_error && level < SKIES_LOG_ERROR) {
            __android_log_print(ANDROID_LOG_ERROR, module, "[%s] %s", level_names[level], message);
        } else {
            __android_log_print(priorities[level], module, "%s", message);
        }
    }
#endif
}

void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) {
    va_list args;
    va_start(args, format);
    skies_vlog(level, module, format, args);
    va_end(args);
}

/*
 * The log on Windows (docs/windows.md, decision 0039). The .exe is a GUI program, so a
 * double-click gives it no console and stderr has no stream; output redirected from a
 * console keeps going where it was sent. Without one, stdout and stderr both append to
 * skies-eternal.log in SDL's pref path for "Skies Eternal" (%APPDATA%\Skies Eternal, the
 * port's own folder), which a tester attaches to a report. Each start keeps the last
 * session's log as skies-eternal.previous.log; a soft reset starts the program again
 * (skies_restart), and SKIES_LOG_CONTINUES makes the new process append to the same
 * session's log instead.
 *
 * On Android (docs/android.md, "The log and crash reports") both streams always go there, in
 * the app's folder on shared storage: the system drops them otherwise. Every start is a new
 * session. What the port and aurora log keeps going to the system's log too (skies_vlog).
 * Elsewhere this does nothing.
 */
void skies_log_to_file_without_console(void) {
#ifdef _WIN32
    char *folder;
    char path[1024];
    char previous[1024];
    int continues;

    /* A GUI program's standard streams have no descriptor (_NO_CONSOLE_FILENO, -2) unless
     * they were redirected. */
    if (fileno(stderr) >= 0) {
        return;
    }
    /* A game launcher's folder for the game's data, where it looks for a crash's log
     * (docs/launchers.md), or the portable download's; else the port's own folder. */
    if (skies_kept_folder() != NULL) {
        folder = SDL_strdup(skies_kept_folder());
    } else {
        folder = SDL_GetPrefPath(NULL, "Skies Eternal");
    }
    if (folder == NULL) {
        return;
    }
    snprintf(path, sizeof(path), "%sskies-eternal.log", folder);
    snprintf(previous, sizeof(previous), "%sskies-eternal.previous.log", folder);
    SDL_free(folder);
    continues = getenv("SKIES_LOG_CONTINUES") != NULL;
    if (!continues) {
        FILE *fresh;
        remove(previous);
        rename(path, previous);
        fresh = fopen(path, "w");
        if (fresh != NULL) {
            fclose(fresh);
        }
        _putenv("SKIES_LOG_CONTINUES=1");
    }
    /* Both appending, so the two streams' lines interleave instead of overwriting. */
    if (freopen(path, "a", stderr) != NULL) {
        freopen(path, "a", stdout);
        /* What writes to the process's standard handles instead (crash_report.c). */
        skies_crash_log_handles(path);
    }
#elif defined(__ANDROID__)
    extern const char skies_version[]; /* generated/skies_version.c */
    const char *folder = skies_user_folder();
    char path[1024];
    char previous[1024];

    if (folder == NULL) {
        return;
    }
    snprintf(path, sizeof(path), "%sskies-eternal.log", folder);
    snprintf(previous, sizeof(previous), "%sskies-eternal.previous.log", folder);
    rename(path, previous); /* over the one before */
    /* Both appending, so the two streams' lines interleave instead of overwriting. */
    if (freopen(path, "a", stderr) == NULL || freopen(path, "a", stdout) == NULL) {
        skies_log(SKIES_LOG_WARNING, "skies::log", "no log file in %s", folder);
        return;
    }
    /* A library's last words before it aborts go to stderr without a flush. */
    setvbuf(stderr, NULL, _IONBF, 0);
    skies_crash_log_handles(path);
    skies_log(SKIES_LOG_INFO, "skies::log", "Skies Eternal %s", skies_version);
#endif
}

void skies_show_error(const char *message) {
    skies_log(SKIES_LOG_ERROR, "skies", "%s", message);
    if (background) {
        return;
    }
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Skies Eternal", message, NULL);
}

int skies_background_mode(void) { return background; }

void skies_background_enable(void) {
    background = 1;
    /* SDL then leaves the app in the background instead of activating it, and shows the window
     * without giving it the keyboard. */
    SDL_SetHint(SDL_HINT_MAC_BACKGROUND_APP, "1");
    SDL_SetHint(SDL_HINT_WINDOW_ACTIVATE_WHEN_SHOWN, "0");
}

void skies_background_apply(void) {
    /* The window never takes the keyboard, not by a click on it either: a P typed in another app as a
     * scripted run started reached photo mode, which held the game still. */
    SDL_SetWindowFocusable(aurora_get_window(), false);
#ifdef __APPLE__
    /* [NSApp setActivationPolicy:NSApplicationActivationPolicyProhibited]: no Dock icon or menu
     * bar, and macOS never brings it to the front, while the window still shows and renders. (An
     * accessory app, policy 1, was made the front one at times.) */
    void *app = ((void *(*)(void *, void *))objc_msgSend)(objc_getClass("NSApplication"),
                                                          sel_registerName("sharedApplication"));
    ((signed char (*)(void *, void *, long))objc_msgSend)(app, sel_registerName("setActivationPolicy:"), 2);
#endif
}

/*
 * skies_at_exit (port).
 * Game: none.
 * In: handler, what to run when the session ends through skies_exit.
 * Out: none.
 * Side effects: registers it with atexit; on Android, where skies_exit skips atexit's handlers,
 *   keeps it in a list that skies_exit runs instead, newest first as atexit does.
 * Confirmed: Odin 2 Portal, 2026-12-22: the audio trace's summary and --dump-audio's length
 *   survive a scripted end and a task removal.
 */
#ifdef __ANDROID__
static void (*exit_handlers[8])(void);
static unsigned int exit_handler_count;
#endif

void skies_at_exit(void (*handler)(void)) {
#ifdef __ANDROID__
    if (exit_handler_count < sizeof(exit_handlers) / sizeof(exit_handlers[0])) {
        exit_handlers[exit_handler_count++] = handler;
    }
#else
    atexit(handler);
#endif
}

/*
 * skies_exit (port).
 * Game: none.
 * In: status, the process's exit status.
 * Out: does not return.
 * Side effects: writes what is still pending (the console, coverage, captures, a save state), closes the disc,
 *   shuts aurora down and ends the process. On Android it runs skies_at_exit's handlers and
 *   flushes stdio itself, then _exit: exit() would destroy the libraries' global mutexes while
 *   Android's own threads (hwuiTask, VsyncReceiver) and the refresh clock still take them, and
 *   the process aborted on "pthread_mutex_lock called on a destroyed mutex" (187 of 262 logged
 *   Odin runs, the development notes).
 * Confirmed: Odin 2 Portal, 2026-12-22: 0 of 22 exits crashed (13 --frames ends, 7 task
 *   removals, 2 game overs) against 4 of 8 with exit(); a save made just before is kept.
 *   Odin 3 Portal, the same day: 0 of 15 against 6 of 6.
 */
void skies_exit(int status) {
    if (status == 0) {
        aurora_complete_frame(); /* a frame aurora is still reading: its trace line and captures */
    }
    skies_console_flush();
    skies_coverage_write();
    skies_capture_finish();
    skies_state_slots_finish();
    aurora_dvd_close();
    skies_look_pipelines_stop();
    aurora_shutdown();
#ifdef __ANDROID__
    while (exit_handler_count > 0) {
        exit_handlers[--exit_handler_count]();
    }
    fflush(NULL);
    _exit(status);
#else
    exit(status);
#endif
}

/*
 * The game's soft reset (a game over's return to the title, or the console's reset
 * button) runs boot again in the same session: main loops back to game_boot, which
 * on the console clears the static data band (boot_clear_static_data_band), keeping the resource
 * cache's directory, and boots again. The host keeps its state in places the game's
 * clear can't reach (its own layouts of retail data, aurora, the converters'
 * registries), so it restarts the process instead, with the arguments it was given.
 * Options tied to frames of the first session (scripted input, captures) would replay
 * from frame 0, so they are dropped; the rest (the card, cheats, recording) stay, and a
 * recording file is kept as NAME.1 when the new session starts its own.
 */
static int saved_argc;
static char **saved_argv;
static int first_argc; /* as the process was started, before the launcher's flags */
static char **first_argv;

void skies_restart_configure(int argc, char *argv[]) {
    if (first_argv == NULL) {
        first_argc = argc;
        first_argv = argv;
    }
    saved_argc = argc;
    saved_argv = argv;
}

#if defined(__ANDROID__)
void skies_restart(void) {
    skies_log(SKIES_LOG_INFO, "skies::main", "soft reset: restarting is not supported here; ending the session");
    skies_exit(0);
}
void skies_restart_launcher(const char *deck) {
    (void)deck;
    skies_exit(0);
}
#else
#ifdef _WIN32
#include "replace_process.h"
#else
#include <unistd.h>
#endif
#include <string.h>

void skies_restart_launcher(const char *deck) {
    SDL_setenv_unsafe("SKIES_LAUNCHER_DECK", deck, 1); /* skies_launcher_run reads and clears it */
    saved_argc = first_argc;
    saved_argv = first_argv;
    skies_restart();
}

void skies_restart(void) {
    /* The function trace's files keep the run before the reset (src/devtools/coverage.c). */
    static const char *const dropped[] = {"--press",          "--replay-pad", "--autopilot",    "--capture",
                                          "--capture-dir",    "--trace-coverage", "--trace-fn", "--trace-fn-log",
                                          "--route",          "--route-log"};
    char **args;
    int count = 0;
    int i;

    if (saved_argv == NULL) {
        skies_exit(0);
    }
    args = calloc((size_t)saved_argc + 2, sizeof(*args));
    for (i = 0; i < saved_argc; i++) {
        size_t k;
        int drop = 0;
        for (k = 0; k < sizeof(dropped) / sizeof(dropped[0]); k++) {
            if (strcmp(saved_argv[i], dropped[k]) == 0) {
                drop = 1;
            }
        }
        if (drop) {
            i++; /* and its value */
            continue;
        }
        args[count++] = saved_argv[i];
    }
    args[count] = NULL;
    skies_coverage_write();
    skies_log(SKIES_LOG_INFO, "skies::main", "soft reset: restarting the game");
    skies_console_flush();
    skies_capture_finish();
    skies_state_slots_finish();
    aurora_dvd_close();
    skies_look_pipelines_stop();
    aurora_shutdown();
#if defined(__linux__)
    /* The running executable itself, however it was started: Steam and a desktop entry
     * start it by a path argv[0] may not repeat (docs/steam-deck.md). */
    execv("/proc/self/exe", args);
#endif
#ifdef _WIN32
    skies_replace_process(args);
#else
    execv(saved_argv[0], args);
#endif
    skies_log(SKIES_LOG_ERROR, "skies::main", "soft reset: could not restart %s; ending the session", saved_argv[0]);
    exit(0);
}
#endif
