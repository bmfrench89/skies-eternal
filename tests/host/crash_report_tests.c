/*
 * Tests of Android's crash reports (src/host/crash_report_android.c), on Linux: children that
 * crash in a few ways, and the report each leaves. tools/checks.sh builds and runs them under
 * the units-only preset, on Linux only:
 *
 *     cmake --build --preset units-only --target crash_report_tests
 *     build/units-only/crash_report_tests
 */

#define _GNU_SOURCE /* dladdr */
#include "platform.h"

#include <dlfcn.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

const char skies_version[] = "v0.0.0-test";

#ifdef __aarch64__
#define CALL 4
#else
#define CALL 1
#endif

static int failures;
static char folder[] = "/tmp/skies-crash-XXXXXX";
static char log_path[64];
static char crash_path[64];

static void (*volatile nowhere)(void);
static int *volatile bad = (int *)16;

static void handler_before(int sig, siginfo_t *info, void *context) {
    (void)info;
    (void)context;
    (void)sig;
    _exit(77);
}

__attribute__((noinline)) static void write_bad(void) { *bad = 1; }
__attribute__((noinline)) static void call_nowhere(void) { nowhere(); }
/* Logs the call to it as the report should name it, then never returns. */
__attribute__((noinline, noreturn)) static void stop_here(void) {
    const char *call = (const char *)__builtin_return_address(0) - CALL;
    Dl_info own;
    dladdr((void *)&stop_here, &own);
    fprintf(stderr, "expected: crash_report_tests+0x%llx\n", (unsigned long long)(call - (const char *)own.dli_fbase));
    abort();
}
__attribute__((noinline)) static void call_stop(void) { stop_here(); }
/* A frame pointer that leads nowhere: the walk must stop, not crash. */
__attribute__((noinline)) static void broken_stack(void) {
#ifdef __x86_64__
    __asm__ volatile("mov $0x1230, %%rbp\n\tmovl $1, 16" ::: "memory");
#else
    __asm__ volatile("mov x29, #0x1230\n\tmov x9, #16\n\tstr w9, [x9]" ::: "x9", "memory");
#endif
}

static char *contents(const char *path) {
    static char text[65536];
    FILE *file = fopen(path, "r");
    size_t got = file != NULL ? fread(text, 1, sizeof(text) - 1, file) : 0;
    if (file != NULL) {
        fclose(file);
    }
    text[got] = '\0';
    return text;
}

static void check(const char *name, const char *text, const char *wanted) {
    if (strstr(text, wanted) == NULL) {
        printf("%s: no \"%s\" in:\n%s\n", name, wanted, text);
        failures++;
    }
}

static int count(const char *text, const char *what) {
    int found = 0;
    for (const char *at = text; (at = strstr(at, what)) != NULL; at++) {
        found++;
    }
    return found;
}

static void crash(const char *name, void (*how)(void), int before, int ended_by, const char *signal_words, int frames) {
    int status = 0;
    pid_t child;

    remove(log_path);
    remove(crash_path);
    fflush(stdout);
    child = fork();
    if (child == 0) {
        if (before) {
            struct sigaction action;
            memset(&action, 0, sizeof(action));
            action.sa_sigaction = handler_before;
            action.sa_flags = SA_SIGINFO;
            sigaction(SIGSEGV, &action, NULL);
        }
        if (freopen(log_path, "a", stderr) == NULL) {
            _exit(1);
        }
        setvbuf(stderr, NULL, _IONBF, 0); /* as log.c does */
        skies_crash_log_handles(log_path);
        skies_crash_reports_install();
        skies_crash_reports_install(); /* main calls it twice */
        for (int i = 0; i < 2000; i++) {
            fprintf(stderr, "line %d of the log\n", i);
        }
        how();
        _exit(2);
    }
    waitpid(child, &status, 0);
    if (before ? !(WIFEXITED(status) && WEXITSTATUS(status) == 77)
               : !(WIFSIGNALED(status) && WTERMSIG(status) == ended_by)) {
        printf("%s: ended with status 0x%x\n", name, status);
        failures++;
    }
    for (int i = 0; i < 2; i++) {
        const char *text = contents(i == 0 ? crash_path : log_path);
        check(name, text, "Skies Eternal crash report\nVersion v0.0.0-test, build ");
        check(name, text, signal_words);
        check(name, text, "line 1999 of the log\n");
        if (count(text, "crash_report_tests+0x") < frames) {
            printf("%s: fewer than %d of its own frames in:\n%s\n", name, frames, text);
            failures++;
        }
        if (strstr(text, "build unknown") != NULL || count(text, "Skies Eternal crash report") != 1) {
            printf("%s: no build id, or more than one report\n", name);
            failures++;
        }
    }
    check(name, contents(crash_path), "The log before it:\nline ");
    {
        const char *text = contents(crash_path);
        const char *expected = strstr(text, "expected: ");
        char frame[64];
        if (expected != NULL && (sscanf(expected, "expected: %63s", frame) != 1 || count(text, frame) != 2)) {
            printf("%s: no frame %s in:\n%s\n", name, frame, text);
            failures++;
        }
    }
}

int main(void) {
    if (mkdtemp(folder) == NULL) {
        return 1;
    }
    snprintf(log_path, sizeof(log_path), "%s/skies-eternal.log", folder);
    snprintf(crash_path, sizeof(crash_path), "%s/skies-eternal-crash.txt", folder);

    crash("a bad write", write_bad, 0, SIGSEGV, "Signal 11 (SIGSEGV", 3);
    crash("a bad write, with a handler before", write_bad, 1, 0, "Signal 11 (SIGSEGV", 3);
    crash("abort", abort, 0, SIGABRT, "Signal 6 (SIGABRT", 0);
    crash("a call that never returns", call_stop, 0, SIGABRT, "Signal 6 (SIGABRT", 2);
    crash("a call to nowhere", call_nowhere, 0, SIGSEGV, "Address (nil)", 2);
    crash("a broken stack", broken_stack, 0, SIGSEGV, "Signal 11 (SIGSEGV", 1);

    remove(log_path);
    remove(crash_path);
    rmdir(folder);
    if (failures == 0) {
        printf("crash_report: all passed\n");
    }
    return failures != 0;
}
