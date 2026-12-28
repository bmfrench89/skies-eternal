/*
 * The interrupt model and OS alarms (plan section 5.4, decision 0003).
 *
 * The game runs on one host thread. Hardware completions are queued, from any
 * thread, and run on the game thread while interrupts are enabled: when
 * OSRestoreInterrupts or OSEnableInterrupts re-enables them, inside polling calls,
 * and at the frame boundary. Retail could take an interrupt at any of those points,
 * so a handler never runs anywhere retail could not have run it. Handlers run with
 * interrupts disabled, as they do on the console.
 */

#include "platform.h"

#include "../features/savestate/save_state.h"
#include <dolphin/os.h>

#include <SDL3/SDL_atomic.h>

#include <string.h>

#define QUEUE_SIZE 256

typedef struct {
    SkiesInterruptHandler handler;
    void *context;
} Pending;

static Pending queue[QUEUE_SIZE];
static unsigned int queue_head;
static unsigned int queue_tail;
static SDL_SpinLock queue_lock;

/* Game thread only. */
static BOOL enabled = TRUE;
static BOOL delivering;

void skies_interrupt_post(SkiesInterruptHandler handler, void *context) {
    SDL_LockSpinlock(&queue_lock);
    if (queue_tail - queue_head == QUEUE_SIZE) {
        SDL_UnlockSpinlock(&queue_lock);
        skies_log(SKIES_LOG_FATAL, "skies::interrupts", "pending-interrupt queue overflow");
        skies_exit(1);
    }
    queue[queue_tail % QUEUE_SIZE] = (Pending){handler, context};
    queue_tail++;
    SDL_UnlockSpinlock(&queue_lock);
}

/* Completions queued for a time, in the order they were queued. */
#define TIMED_SIZE 64

typedef struct {
    SkiesInterruptHandler handler;
    void *context;
    OSTime due;
} Timed;

static Timed timed[TIMED_SIZE];
static unsigned int timed_count;

void skies_interrupt_post_at(SkiesInterruptHandler handler, void *context, long long due) {
    SDL_LockSpinlock(&queue_lock);
    if (timed_count == TIMED_SIZE) {
        SDL_UnlockSpinlock(&queue_lock);
        skies_log(SKIES_LOG_FATAL, "skies::interrupts", "timed-interrupt queue overflow");
        skies_exit(1);
    }
    timed[timed_count++] = (Timed){handler, context, (OSTime)due};
    SDL_UnlockSpinlock(&queue_lock);
}

int skies_interrupt_unpost_at(SkiesInterruptHandler handler, void *context) {
    int removed = 0;
    SDL_LockSpinlock(&queue_lock);
    for (unsigned int i = 0; i < timed_count;) {
        if (timed[i].handler == handler && timed[i].context == context) {
            memmove(&timed[i], &timed[i + 1], (timed_count - i - 1) * sizeof(Timed));
            timed_count--;
            removed++;
        } else {
            i++;
        }
    }
    SDL_UnlockSpinlock(&queue_lock);
    return removed;
}

/* Takes the timed completion that fell due first (the earliest queued among equals),
 * so completions run in time order whatever order other threads queued them in. */
static int pop_due(OSTime now, Pending *out) {
    int found = 0;
    unsigned int first = 0;
    SDL_LockSpinlock(&queue_lock);
    for (unsigned int i = 0; i < timed_count; i++) {
        if (timed[i].due <= now && (!found || timed[i].due < timed[first].due)) {
            first = i;
            found = 1;
        }
    }
    if (found) {
        *out = (Pending){timed[first].handler, timed[first].context};
        memmove(&timed[first], &timed[first + 1], (timed_count - first - 1) * sizeof(Timed));
        timed_count--;
    }
    SDL_UnlockSpinlock(&queue_lock);
    return found;
}

static int pop(Pending *out) {
    int found = 0;
    SDL_LockSpinlock(&queue_lock);
    if (queue_head != queue_tail) {
        *out = queue[queue_head % QUEUE_SIZE];
        queue_head++;
        found = 1;
    }
    SDL_UnlockSpinlock(&queue_lock);
    return found;
}

/*
 * Alarms. The game sets one: the one-second play-time counter (play_time_start_alarm
 * installs play_time_alarm). They run on the game's time base,
 * skies_os_get_time (src/host/os.c): aurora's OSGetTime, or the virtual clock
 * under --fast. Both tick at the console's timer rate (bus clock / 4), so retail tick
 * arithmetic carries over.
 *
 * The game's OSAlarm is its own storage; the host keeps its state here, keyed by
 * the alarm's address, and never writes the game's struct.
 */
#define MAX_ALARMS 8

typedef void (*AlarmHandler)(OSAlarm *alarm, OSContext *context);

typedef struct {
    OSAlarm *alarm;
    AlarmHandler handler;
    OSTime fire;
    OSTime period;
    BOOL armed;
} Alarm;

static Alarm alarms[MAX_ALARMS];

OSTime skies_os_get_time(void); /* src/host/os.c */

static Alarm *find_alarm(OSAlarm *alarm, BOOL create) {
    Alarm *unused = NULL;
    for (int i = 0; i < MAX_ALARMS; ++i) {
        if (alarms[i].alarm == alarm) {
            return &alarms[i];
        }
        if (unused == NULL && alarms[i].alarm == NULL) {
            unused = &alarms[i];
        }
    }
    if (!create) {
        return NULL;
    }
    if (unused == NULL) {
        skies_log(SKIES_LOG_FATAL, "skies::interrupts", "more than %d alarms", MAX_ALARMS);
        skies_exit(1);
    }
    memset(unused, 0, sizeof(*unused));
    unused->alarm = alarm;
    return unused;
}

void OSCreateAlarm(OSAlarm *alarm) {
    Alarm *state = find_alarm(alarm, TRUE);
    state->armed = FALSE;
    state->handler = NULL;
}

/* OSSetPeriodicAlarm: fires at `start`, or the first `start + n * period` after now
 * when `start` has passed (the SDK's InsertAlarm), then every `period` ticks. */
void fn_8023272C(OSAlarm *alarm, OSTime start, OSTime period, AlarmHandler handler) {
    Alarm *state = find_alarm(alarm, TRUE);
    OSTime now = skies_os_get_time();

    state->handler = handler;
    state->period = period;
    state->fire = start;
    if (period > 0 && start < now) {
        state->fire += period * ((now - start) / period + 1);
    }
    state->armed = TRUE;
}

/* OSCancelAlarm */
void fn_802327A8(OSAlarm *alarm) {
    Alarm *state = find_alarm(alarm, FALSE);
    if (state != NULL) {
        state->armed = FALSE;
    }
}

/* Runs alarms that are due. Interrupts are disabled by the caller. */
static void fire_alarms(void) {
    OSTime now = skies_os_get_time();
    for (int i = 0; i < MAX_ALARMS; ++i) {
        Alarm *state = &alarms[i];
        if (!state->armed || now < state->fire) {
            continue;
        }
        if (state->period > 0) {
            state->fire += ((now - state->fire) / state->period + 1) * state->period;
        } else {
            state->armed = FALSE;
        }
        enabled = FALSE;
        state->handler(state->alarm, NULL);
    }
}

static void deliver(void) {
    Pending pending;
    OSTime now;

    if (!enabled || delivering) {
        return;
    }
    delivering = TRUE;
    enabled = FALSE;
    fire_alarms();
    now = skies_os_get_time();
    if (skies_fast()) {
        skies_dvd_settle(now); /* src/sdk/dvd.c */
    }
    while (pop_due(now, &pending)) {
        enabled = FALSE;
        pending.handler(pending.context);
    }
    while (pop(&pending)) {
        enabled = FALSE; /* a handler may have re-enabled them */
        pending.handler(pending.context);
    }
    enabled = TRUE;
    delivering = FALSE;
}

void skies_interrupt_poll(void) { deliver(); }

int skies_interrupt_delivering(void) { return delivering; }

BOOL OSDisableInterrupts(void) {
    BOOL previous = enabled;
    enabled = FALSE;
    return previous;
}

BOOL OSEnableInterrupts(void) {
    BOOL previous = enabled;
    enabled = TRUE;
    deliver();
    return previous;
}

BOOL OSRestoreInterrupts(BOOL level) {
    BOOL previous = enabled;
    enabled = level ? TRUE : FALSE;
    if (enabled) {
        deliver();
    }
    return previous;
}

/* Save states (src/features/savestate): what is queued, and the alarms. */
void skies_state_interrupts(SkiesState *state) {
    SDL_LockSpinlock(&queue_lock);
    SKIES_STATE_VALUE(state, queue);
    SKIES_STATE_VALUE(state, queue_head);
    SKIES_STATE_VALUE(state, queue_tail);
    SKIES_STATE_VALUE(state, timed);
    SKIES_STATE_VALUE(state, timed_count);
    SDL_UnlockSpinlock(&queue_lock);
    SKIES_STATE_VALUE(state, enabled);
    SKIES_STATE_VALUE(state, alarms);
}
