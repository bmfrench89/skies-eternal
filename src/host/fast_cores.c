/*
 * The two busiest threads on the fast cores while a scene is heavy (Android; --fps).
 *
 * A Snapdragon 8 Elite (the Odin 3) has six cores and two much faster ones. Android moves a
 * thread to those only when it fills a slower core almost wholly (95%), and the game's thread,
 * which waits for its next tick once the pictures are made, never does: session 39's cutscene
 * of 7,000 draws (tick 35,349) ran on the slower six at 76%, missed its pictures' refreshes and
 * was brought down to 30 pictures a second with both fast cores idle (Odin 3, 2026-12-22).
 *
 * So the game says when it needs them: after two ticks running whose work for their pictures is
 * heavy, the game's thread and aurora's FIFO processor, which it waits for, are kept to the fast
 * cores, until the work has been calm for a while (fast_cores_step, fast_cores.h). A calm scene
 * stays off them: they clock down under it, and the same tick took longer there (11.9 ms against
 * 9.4), for more power.
 *
 * Only where there are at least two fast cores, a fifth faster than the rest or more: with a
 * single one (the Odin 2's Snapdragon 8 Gen 2) the two threads would share it, and with a small
 * difference there is nothing to gain. Speeds are the ones the cores may reach now
 * (scaling_max_freq), read each time, as a handheld's performance mode changes them.
 *
 * Only where the threads run changes, nothing they draw. SKIES_FAST_CORES=0 leaves the cores to
 * Android, =1 keeps the threads on the fast ones throughout, from the 60th tick on (to measure
 * either).
 */

#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "platform.h"

#include "fast_cores.h"

#if defined(__ANDROID__)

#include <stdbool.h>

#include <aurora/gfx.h>

#include <dirent.h>
#include <errno.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MODULE "skies::cores"
#define CORES_MAX 64
#define FASTER_BY 120 /* hundredths of the next speed the fast cores must reach */
#define RETRY_TICKS 300

enum { FAST_NEVER, FAST_WHEN_HEAVY, FAST_ALWAYS };

typedef struct MovedThread {
    pid_t id;
    cpu_set_t before; /* the cores it had */
} MovedThread;

static MovedThread moved[2];
static int moved_count;
static cpu_set_t fast; /* the cores they are on */

static long core_speed(int core, const char *name) {
    char path[96];
    long speed = 0;
    FILE *file;
    snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/cpufreq/%s", core, name);
    file = fopen(path, "r");
    if (file != NULL) {
        if (fscanf(file, "%ld", &speed) != 1) {
            speed = 0;
        }
        fclose(file);
    }
    return speed;
}

/* The fast cores among those the game may use, their speed and the next one down, in kHz. Returns
 * how many there are, 0 where the game has no use for them (above). */
static int find_fast_cores(cpu_set_t *cores, long *speed, long *next) {
    cpu_set_t allowed;
    long speeds[CORES_MAX] = {0};
    int count = 0;
    *speed = *next = 0;
    CPU_ZERO(cores);
    if (sched_getaffinity(0, sizeof(allowed), &allowed) != 0) {
        return 0;
    }
    for (int core = 0; core < CORES_MAX; core++) {
        if (CPU_ISSET(core, &allowed)) {
            speeds[core] = core_speed(core, "scaling_max_freq");
            if (speeds[core] == 0) {
                speeds[core] = core_speed(core, "cpuinfo_max_freq");
            }
            if (speeds[core] == 0) {
                return 0; /* a core whose speed is unknown could be any */
            }
            if (speeds[core] > *speed) {
                *speed = speeds[core];
            }
        }
    }
    for (int core = 0; core < CORES_MAX; core++) {
        if (speeds[core] != 0 && speeds[core] == *speed) {
            CPU_SET(core, cores);
            count++;
        } else if (speeds[core] > *next) {
            *next = speeds[core];
        }
    }
    return count >= 2 && *next != 0 && *speed * 100 >= *next * FASTER_BY ? count : 0;
}

/* Puts each moved thread back on the cores it had, and with them any thread the game's started in
 * between: a new thread takes the cores of the one that starts it. */
static void let_go(void) {
    DIR *tasks = opendir("/proc/self/task");
    for (int i = 0; i < moved_count; i++) {
        sched_setaffinity(moved[i].id, sizeof(moved[i].before), &moved[i].before);
    }
    if (tasks != NULL && moved_count != 0) {
        const struct dirent *entry;
        while ((entry = readdir(tasks)) != NULL) {
            const pid_t id = (pid_t)atoi(entry->d_name);
            cpu_set_t has;
            if (id > 0 && sched_getaffinity(id, sizeof(has), &has) == 0 && CPU_EQUAL(&has, &fast)) {
                sched_setaffinity(id, sizeof(moved[0].before), &moved[0].before);
            }
        }
    }
    if (tasks != NULL) {
        closedir(tasks);
    }
    moved_count = 0;
}

/* Keeps the two threads to the fast cores. Returns whether both are. */
static int move(void) {
    const pid_t threads[2] = {gettid(), (pid_t)aurora_fifo_thread_id()};
    long speed, next;
    const int count = find_fast_cores(&fast, &speed, &next);
    if (count == 0 || threads[1] == 0) {
        return 0;
    }
    for (int i = 0; i < 2; i++) {
        MovedThread *thread = &moved[moved_count];
        thread->id = threads[i];
        if (sched_getaffinity(thread->id, sizeof(thread->before), &thread->before) != 0 ||
            sched_setaffinity(thread->id, sizeof(fast), &fast) != 0) {
            skies_log(SKIES_LOG_WARNING, MODULE, "a thread could not be kept to the fast cores: %s", strerror(errno));
            let_go();
            return 0;
        }
        moved_count++;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "the game's thread and the FIFO's are on the %d fast cores (%ld MHz; the next %ld)",
              count, speed / 1000, next / 1000);
    return 1;
}

/*
 * skies_fast_cores_tick (port; --fps on Android).
 * Game: none.
 * In: called on the game's thread as each tick's pictures are done, with the host time the tick's
 *   work for them took, in ns (skies_frame_rate_tick_end).
 * Out: nothing.
 * Side effects: keeps the game's thread and aurora's FIFO processor to the fast cores, or puts
 *   them back on the ones they had (above); logs each change. A move that fails is tried again
 *   ten seconds later at the soonest (a performance mode may have changed by then).
 * Confirmed: Odin 3, 2026-12-22 (docs/perf.md, "The Odin 3's fast cores"). Session 39's heavy shot
 *   at --fps 60: 21.6 ms a tick against 26.8, and 60 pictures a second in three runs of three where
 *   it had dropped to 30 in three of three. The threads went at tick 35,351 and were let go at
 *   35,560 in each run.
 */
void skies_fast_cores_tick(unsigned long long work_ns) {
    static SkiesFastCores state;
    static int when = -1;
    /* Ticks before a move is tried again after one failed; at first, time for aurora's replay
     * helpers to start, which would take the fast cores from the game's thread (=1). */
    static unsigned int wait = 60;
    static int said_none;
    int want;
    if (when < 0) {
        const char *said = getenv("SKIES_FAST_CORES");
        when = said == NULL ? FAST_WHEN_HEAVY : strcmp(said, "0") == 0 ? FAST_NEVER : FAST_ALWAYS;
    }
    if (when == FAST_NEVER) {
        return;
    }
    if (wait != 0) {
        wait--;
        return;
    }
    want = when == FAST_ALWAYS || fast_cores_step(&state, work_ns);
    if (want == (moved_count != 0)) {
        return;
    }
    if (!want) {
        let_go();
        skies_log(SKIES_LOG_INFO, MODULE, "the scene is calm: the cores are Android's to choose again");
    } else if (!move()) {
        memset(&state, 0, sizeof(state));
        wait = RETRY_TICKS;
        if (!said_none) {
            said_none = 1;
            skies_log(SKIES_LOG_INFO, MODULE, "no fast cores to keep the game's threads to: they are Android's to choose");
        }
    }
}

#else

void skies_fast_cores_tick(unsigned long long work_ns) { (void)work_ns; }

#endif
