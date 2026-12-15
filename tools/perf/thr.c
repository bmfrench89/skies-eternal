/* thr PID: one line per thread of a process, "tid user_s system_s name" (macOS,
 * proc_pidinfo PROC_PIDTHREADID64INFO; tid is the number `sample` prints as Thread_<tid>).
 * tools/perf/bench.py builds and polls it. */
#include <libproc.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/proc_info.h>

#ifndef PROC_PIDLISTTHREADIDS
#define PROC_PIDLISTTHREADIDS 28 /* private in libproc.h */
#endif

int main(int argc, char **argv) {
    uint64_t ids[4096];
    int pid;
    int n;

    if (argc < 2) {
        fprintf(stderr, "usage: thr PID\n");
        return 2;
    }
    pid = atoi(argv[1]);
    n = proc_pidinfo(pid, PROC_PIDLISTTHREADIDS, 0, ids, sizeof ids);
    if (n <= 0) {
        perror("PROC_PIDLISTTHREADIDS");
        return 1;
    }
    n /= (int)sizeof(uint64_t);
    for (int i = 0; i < n; i++) {
        struct proc_threadinfo info;
        if (proc_pidinfo(pid, PROC_PIDTHREADID64INFO, ids[i], &info, sizeof info) != sizeof info) {
            continue;
        }
        /* pth_user_time and pth_system_time are nanoseconds */
        printf("%llu %.4f %.4f %s\n", (unsigned long long)ids[i], info.pth_user_time / 1e9,
               info.pth_system_time / 1e9, info.pth_name[0] ? info.pth_name : "-");
    }
    return 0;
}
