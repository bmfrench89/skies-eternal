/*
 * The audio hardware under MusyX (decision 0006, plan section 5.5).
 *
 * MusyX is decomp C. Under it the console has three pieces of hardware, which the
 * host replaces:
 *
 * - AI DMA. MusyX plays four 0x280-byte buffers at 32 kHz and does its sound frame
 *   from the DMA callback (fn_802850C4). A host timer keeps that rate, one
 *   callback every 5 ms on a schedule kept from the DMA's start, queued as an
 *   interrupt. Under --fast the buffers end on the virtual clock instead
 *   (skies_ai_advance), so sound frames keep their rate relative to video fields;
 *   while fast-forward runs the game faster than real time (skies_ai_speed), they end
 *   on that clock slowed by the same factor, so they keep real time instead.
 *   Each sound frame's 160 samples come out of the host DSP and go to the host's
 *   audio output (audio_output.c), so the output runs at the AI's rate.
 * - The DSP. MusyX starts a task with its microcode, then sends each frame's
 *   command list by mailbox (fn_8028541C) and waits for the task's resume callback.
 *   The host never runs the microcode: the task's init callback runs when it is
 *   added, and its resume callback runs after each command list is mailed, before
 *   the next DMA interrupt, as the console's DSP finishes a list in less than a
 *   buffer's time (deliver_ai). Before that resume, the host DSP (dsp.c) runs the
 *   list: it decodes and mixes the voices it links and outputs the frame.
 * - ARAM, which aurora emulates (lib/dolphin/AR.cpp). Transfers into and out of
 *   it complete at once (skies_aram_write and skies_aram_read): MusyX's ARAM queue
 *   (src/game/include/musyx_aram.h) and the game's resource cache (aram_cache_fill_step,
 *   aram_cache_read_back) are overridden to use them.
 *
 * It also keeps the host work areas of MusyX's aux effects (src/game/include/musyx_aux.h),
 * which outgrow their retail structs on a 64-bit host.
 */

#include "../features/savestate/save_state.h"
#include "platform.h"

#include <dolphin/types.h>
#include <dolphin/ar.h>

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL_atomic.h>
#include <SDL3/SDL_timer.h>

#define MODULE "skies::audio"
#define AI_PERIOD_NS 5000000ull /* 0x280 bytes = 160 stereo samples at 32 kHz */
#define AI_PERIOD_TICKS 202500ull /* the same 5 ms in timer ticks: 40.5 MHz / 200 */
/* The most DMA interrupts one delivery catches up on; the rest are dropped, a gap in the
 * sound rather than a burst after a stall. 8 is 40 ms: more than a tick's longest stretch
 * without a delivery under --fps on a handheld (Alfonso's bridge at --fps 60 on an Odin 2
 * Portal went 22 ms, and a slower device longer), so a tick that runs long costs no sound.
 * It was 4 (20 ms), which dropped 9% of the sound frames there (the development notes
 * "Hand out sound work across any long stretch"). */
#define AI_MAX_CATCH_UP 8

/* --------------------------------------------------------------------------- */
/* AI */

typedef void (*AIDMACallback)(void);

static AIDMACallback ai_callback;
static SDL_TimerID ai_timer;
static SDL_AtomicInt ai_due;
static SDL_AtomicInt ai_posted;
/* The host time the current buffer ends: the timer thread's, once DMA starts. */
static Uint64 ai_next_ns;
/* The spell skip (src/features/fastforward/spell_skip.cpp): buffers per buffer of real
 * time on the host's clock, so the sound frames keep pace with ticks run faster than the
 * console's (skies_ai_host_speed). */
static SDL_AtomicInt ai_host_speed = {1};
/* Display sync (src/host/vi.c, docs/display-sync.md): a buffer's length on the host's clock,
 * in ns, so the buffers keep pace with fields made to last a share of the display's refresh
 * (skies_ai_host_period). AI_PERIOD_NS otherwise. */
static SDL_AtomicInt ai_period_ns = {(int)AI_PERIOD_NS};
/* --fast: whether DMA runs, and the virtual time the current buffer ends. */
static BOOL ai_fast_running;
static unsigned long long ai_fast_next;

/*
 * deliver_ai (port; the AI DMA, decision 0006).
 * Game: none. Ends an AI buffer on the game thread, as the console's DMA-done interrupt does.
 * In: ai_due (buffers ended, from the timer thread), ai_host_speed.
 * Out: none.
 * Side effects: calls the AI callback (MusyX's sound frame) once, re-queues itself while more
 *   are due, and drops what is due beyond AI_MAX_CATCH_UP times the host speed (logged under
 *   SKIES_AUDIO_TRACE).
 * Confirmed: every run with sound; the catch-up limit on the Odin 2 Portal, 2026-12-18
 *   (build/thor-stutter/143).
 *
 * Game thread, from the interrupt queue: one DMA-done interrupt per period that
 * passed, up to AI_MAX_CATCH_UP, so a stall does not turn into a burst. Under --fast every
 * buffer that ended on the virtual clock gets its interrupt: the clock has no stalls.
 *
 * One interrupt per delivery: when more are due, the handler queues itself again
 * behind what the callback queued. The callback mails MusyX's command list, and the
 * host DSP's resume (deliver_dsp_resume) must reach MusyX before the next DMA
 * interrupt does, as on the console, where the DSP finishes a list well inside a
 * buffer's 5 ms. MusyX's salCallback (fn_802850C4) does no sound frame for an
 * interrupt that finds the DSP busy; it only marks one as owed, which the resume
 * (fn_8028517C) then does. Interrupts run back to back would lose all but one of
 * their frames. */
static void deliver_ai(void *context) {
    int due = SDL_GetAtomicInt(&ai_due);
    (void)context;
    const int catch_up = AI_MAX_CATCH_UP * SDL_GetAtomicInt(&ai_host_speed);
    if (due > catch_up && !skies_fast()) {
        static int traced = -1;
        if (traced < 0) {
            traced = getenv("SKIES_AUDIO_TRACE") != NULL;
        }
        if (traced) {
            skies_log(SKIES_LOG_WARNING, MODULE, "frame %u: %d sound frames were due at once; dropped %d",
                      skies_vi_frames(), due, due - catch_up);
        }
        SDL_AddAtomicInt(&ai_due, catch_up - due);
        due = catch_up;
    }
    if (due > 0) {
        SDL_AddAtomicInt(&ai_due, -1);
        if (ai_callback != NULL) {
            ai_callback();
        }
    }
    SDL_SetAtomicInt(&ai_posted, 0);
    if (SDL_GetAtomicInt(&ai_due) > 0 && SDL_CompareAndSwapAtomicInt(&ai_posted, 0, 1)) {
        skies_interrupt_post(deliver_ai, NULL);
    }
}

static void queue_ai(int count) {
    SDL_AddAtomicInt(&ai_due, count);
    if (SDL_CompareAndSwapAtomicInt(&ai_posted, 0, 1)) {
        skies_interrupt_post(deliver_ai, NULL);
    }
}

/* Timer thread: queues an interrupt for every buffer that ended by now, on a
 * schedule kept from the DMA's start, and sleeps until the next one ends. The timer
 * wakes late by a variable amount, and counting one buffer per wake-up would run
 * the buffers slow by that much. */
static Uint64 SDLCALL ai_tick(void *userdata, SDL_TimerID id, Uint64 interval) {
    Uint64 now = SDL_GetTicksNS();
    const Uint64 period = (Uint64)SDL_GetAtomicInt(&ai_period_ns) / (Uint64)SDL_GetAtomicInt(&ai_host_speed);
    int due = 0;
    (void)userdata;
    (void)id;
    (void)interval;
    while (ai_next_ns <= now) {
        due++;
        ai_next_ns += period;
    }
    if (due > 0) {
        queue_ai(due);
    }
    return ai_next_ns - now;
}

/* --fast: the AI's clock, the virtual clock divided by the game's speed since the last
 * change (skies_ai_speed). At speed 1 throughout it is the virtual clock. */
static unsigned int ai_speed = 1;
static unsigned long long ai_anchor_virtual;
static unsigned long long ai_anchor_audio;

static unsigned long long ai_fast_time(void) {
    return ai_anchor_audio + (skies_fast_time() - ai_anchor_virtual) / ai_speed;
}

/*
 * skies_ai_speed (port; --fast with fast-forward).
 * Game: none. Keeps the sound at real time while the game's ticks run faster.
 * In: speed, game fields per field of the sound's time (1 is the console's).
 * Out: none.
 * Side effects: under --fast, from the current virtual instant the AI buffers end on the
 *   virtual clock divided by speed, so a game held to `speed` times real time (--pace)
 *   still makes 200 sound frames a second of real time: MusyX's sequencer, which steps on
 *   sound frames, keeps the music's tempo and pitch, and the output plays at its own rate.
 *   The game then makes 1/speed of the sound frames a tick it otherwise would. Without
 *   --fast the AI runs on the host's clock, which fast-forward never touches.
 * Confirmed: Mac runs, 2026-11-26 (docs/fast-forward.md).
 */
void skies_ai_speed(unsigned int speed) {
    unsigned long long audio = ai_fast_time();
    if (speed == 0) {
        speed = 1;
    }
    ai_anchor_virtual = skies_fast_time();
    ai_anchor_audio = audio;
    ai_speed = speed;
}

/*
 * skies_ai_host_speed (port; the spell skip).
 * Game: none. Without --fast, makes the AI's buffers end `speed` times as often as real
 *   time, so a game whose ticks run that much faster (skies_game_speed) still makes the
 *   console's sound frames per tick: a wait on the sound ends on the tick it would at the
 *   console's speed. The output must then play `speed` times as fast, or be silenced.
 * In: speed, buffers per buffer of real time (1 is the console's).
 * Out: none.
 * Side effects: from the next buffer on, the timer thread's period is 1/speed of 5 ms, and
 *   the interrupts delivered at once after a stall may be that many times as many. Under
 *   --fast the buffers keep the virtual clock (skies_ai_advance) and this changes nothing.
 * Confirmed: Mac runs of the spell skip (docs/fast-forward.md, "Skipping a spell").
 */
void skies_ai_host_speed(unsigned int speed) {
    SDL_SetAtomicInt(&ai_host_speed, speed != 0 ? (int)speed : 1);
}

/*
 * skies_ai_host_period (port; display sync, src/host/vi.c).
 * Game: none. Without --fast, makes an AI buffer last `period_ns` of the host's clock instead
 *   of 5 ms, so that while display sync makes each field a share of the display's refresh
 *   (0.17% shorter on a 60 Hz screen) a field still holds the console's 1001/300 buffers:
 *   the game makes the same sound frames a tick, and the output plays them that much faster
 *   (skies_audio_output_rate).
 * In: period_ns, the buffer's length in ns (AI_PERIOD_NS, 5 ms, is the console's).
 * Out: none.
 * Side effects: the timer thread counts buffers at the new length from its next wake-up; the
 *   schedule keeps its place (a buffer under way ends at the time already set). Under --fast
 *   the buffers keep the virtual clock and this changes nothing.
 * Confirmed: not yet run on a device.
 */
void skies_ai_host_period(unsigned int period_ns) {
    SDL_SetAtomicInt(&ai_period_ns, period_ns != 0 ? (int)period_ns : (int)AI_PERIOD_NS);
}

/* A field (1001/60000 s) holds 1001/300 buffers; counting both in timer ticks
 * (675675 and 202500) keeps the ratio exact. */
void skies_ai_advance(void) {
    unsigned long long now = ai_fast_time();
    int due = 0;
    while (ai_fast_running && ai_fast_next <= now) {
        due++;
        ai_fast_next += AI_PERIOD_TICKS;
    }
    if (due > 0) {
        queue_ai(due);
    }
}

/* AIInit */
void fn_80241AB4(u8 *stack) { (void)stack; }

/* AIRegisterDMACallback */
void *fn_802416A0(void *callback) {
    AIDMACallback previous = ai_callback;
    ai_callback = (AIDMACallback)callback;
    return (void *)previous;
}

/* AIInitDMA. MusyX passes the buffer's physical address, which a 64-bit host
 * truncates; the host DSP sends the samples to the audio output instead, so it is
 * ignored. */
void fn_802416E4(u32 address, u32 length) {
    (void)address;
    (void)length;
}

/* AIStartDMA */
void fn_8024176C(void) {
    if (skies_fast()) {
        if (!ai_fast_running) {
            ai_fast_running = TRUE;
            ai_fast_next = ai_fast_time() + AI_PERIOD_TICKS;
        }
        return;
    }
    if (ai_timer == 0) {
        ai_next_ns = SDL_GetTicksNS() + (Uint64)SDL_GetAtomicInt(&ai_period_ns);
        ai_timer = SDL_AddTimerNS((Uint64)SDL_GetAtomicInt(&ai_period_ns), ai_tick, NULL);
        if (ai_timer == 0) {
            skies_log(SKIES_LOG_ERROR, MODULE, "could not start the audio clock: %s", SDL_GetError());
        }
    }
}

/* AIStopDMA */
void fn_80241784(void) {
    ai_fast_running = FALSE;
    if (ai_timer != 0) {
        SDL_RemoveTimer(ai_timer);
        ai_timer = 0;
    }
}

/* --------------------------------------------------------------------------- */
/* DSP */

/* MusyX's task record, with the host layout fn_8028532C (salInitDsp) builds it in:
 * the init and resume callbacks are its field_28 and field_2C. */
typedef struct MusyXTask {
    u32 field_00;
    u32 field_04;
    u32 field_08;
    void *field_0C;
    u32 field_10;
    u32 field_14;
    void *field_18;
    u32 field_1C;
    u32 field_20;
    u16 field_24;
    u16 field_26;
    void (*init_callback)(void);
    void (*resume_callback)(void);
    u32 field_30;
    u32 field_34;
} MusyXTask;

static MusyXTask *dsp_task;
static BOOL dsp_awaiting_token;

static void deliver_dsp_init(void *context) {
    MusyXTask *task = context;
    if (task->init_callback != NULL) {
        task->init_callback();
    }
}

static void deliver_dsp_resume(void *context) {
    MusyXTask *task = context;
    if (task->resume_callback != NULL) {
        task->resume_callback();
    }
}

/* DSPInit */
void fn_80243E44(void) {}

/* DSPAddTask. salInitDsp spins until the init callback has run, with interrupts
 * enabled but without a polling call, so the callback is delivered here when
 * interrupts allow it rather than left for a later poll. */
void *fn_80243FA0(void *task) {
    dsp_task = task;
    dsp_awaiting_token = FALSE;
    skies_interrupt_post(deliver_dsp_init, task);
    skies_interrupt_poll();
    return task;
}

/* DSPSendMailToDSP. A command list goes out as a 0xBABExxxx mail (its length)
 * followed by its address, a guest address (fn_8028541C); the host DSP runs the
 * list at once (dsp.c) and resumes the task. */
void fn_80243E30(u32 mail) {
    if ((mail >> 16) == 0xBABE) {
        dsp_awaiting_token = TRUE;
        return;
    }
    if (dsp_awaiting_token && dsp_task != NULL) {
        void *list = skies_host_address(mail);
        dsp_awaiting_token = FALSE;
        if (list != NULL) {
            skies_dsp_run(list);
        }
        skies_interrupt_post(deliver_dsp_resume, dsp_task);
    }
}

/* SKIES_DSP_TRACE: the delay salCtrlDsp passes salBuildCommandList (fn_80285490, the
 * time since the AI interrupt), whose cycle estimate drops every voice once it
 * passes the frame's budget (about 4.8 ms). Logs the largest every 1000 lists. */
void skies_musyx_delay_trace(u32 delay) {
    static int traced = -1;
    static u32 count;
    static u32 largest;
    static u32 over;
    if (traced < 0) {
        traced = getenv("SKIES_DSP_TRACE") != NULL;
    }
    if (!traced) {
        return;
    }
    largest = delay > largest ? delay : largest;
    over += delay > 4800;
    if (++count == 1000) {
        skies_log(SKIES_LOG_INFO, MODULE, "1000 lists: largest delay %u, %u over 4800", largest, over);
        count = 0;
        largest = 0;
        over = 0;
    }
}

/* DSPCheckMailToDSP: the host DSP reads its mail at once. */
u32 fn_80243DF8(void) { return 0; }

/* DSPHalt, DSPGetDMAStatus and DSPReset (salExitDsp). */
void fn_80243F50(void) {}

u32 fn_80243F90(void) { return 0; }

void fn_80243F08(void) {}

/* --------------------------------------------------------------------------- */
/* AR and ARQ (what aurora's AR.cpp does not define) */

/* What an ARQ transfer does, at once: copies between main memory and aurora's ARAM.
 * A range outside ARAM is logged and not copied. */
static int aram_range(u32 aram, u32 length, const char *what) {
    if (ARGetStorageAddress() != NULL && aram <= ARGetSize() && length <= ARGetSize() - aram) {
        return 1;
    }
    skies_log(SKIES_LOG_ERROR, MODULE, "ARAM %s of 0x%X bytes at 0x%X is outside ARAM (0x%X bytes)", what, length,
              aram, ARGetSize());
    return 0;
}

void skies_aram_write(u32 aram, const void *source, u32 length) {
    if (aram_range(aram, length, "write")) {
        memcpy((u8 *)ARGetStorageAddress() + aram, source, length);
    }
}

void skies_aram_read(void *destination, u32 aram, u32 length) {
    if (aram_range(aram, length, "read")) {
        memcpy(destination, (const u8 *)ARGetStorageAddress() + aram, length);
        skies_gx_memory_written(destination, length);
    }
}

/* ARGetDMAStatus: no DMA is ever in flight. */
u32 fn_80241FC8(void) { return 0; }

/* ARGetBaseAddress: the SDK reserves the first 0x4000 bytes of ARAM. */
u32 fn_802421B8(void) { return 0x4000; }

/* ARGetSize */
u32 fn_802421C0(void) { return ARGetSize(); }

static u32 arq_chunk_size = 0x1000;

/* ARQSetChunkSize */
void fn_80243DD0(u32 size) { arq_chunk_size = (size + 0x1F) & ~0x1Fu; }

/* ARQGetChunkSize */
u32 fn_80243DF0(void) { return arq_chunk_size; }

/* --------------------------------------------------------------------------- */
/* Aux effect work areas (src/game/include/musyx_aux.h) */

#define AUX_WORK_SLOTS 4 /* the game has two effects, reverb HI and chorus */

typedef struct AuxWork {
    const void *aux;
    void *work;
    unsigned int size;
} AuxWork;

static AuxWork aux_works[AUX_WORK_SLOTS];

void *skies_musyx_aux_work(const void *aux, unsigned int size) {
    AuxWork *slot = NULL;
    int i;
    for (i = 0; i < AUX_WORK_SLOTS; i++) {
        if (aux_works[i].aux == aux) {
            if (aux_works[i].size != size) {
                skies_log(SKIES_LOG_FATAL, MODULE, "aux effect %p used with work areas of 0x%X and 0x%X bytes", aux,
                          aux_works[i].size, size);
                skies_exit(1);
            }
            return aux_works[i].work;
        }
        if (slot == NULL && aux_works[i].aux == NULL) {
            slot = &aux_works[i];
        }
    }
    if (slot == NULL) {
        skies_log(SKIES_LOG_FATAL, MODULE, "more than %d aux effects at once", AUX_WORK_SLOTS);
        skies_exit(1);
    }
    slot->work = calloc(1, size);
    if (slot->work == NULL) {
        skies_log(SKIES_LOG_FATAL, MODULE, "out of memory for a 0x%X-byte aux effect work area", size);
        skies_exit(1);
    }
    slot->aux = aux;
    slot->size = size;
    return slot->work;
}

void skies_musyx_aux_release(const void *aux) {
    int i;
    for (i = 0; i < AUX_WORK_SLOTS; i++) {
        if (aux_works[i].aux == aux) {
            free(aux_works[i].work);
            aux_works[i].aux = NULL;
            aux_works[i].work = NULL;
            aux_works[i].size = 0;
            return;
        }
    }
}

/* Save states (src/features/savestate): the AI's clock, the DSP's task and the aux effects'
 * work areas. In real time the sound frames due when the state was saved are dropped. */
void skies_state_audio(SkiesState *state) {
    AuxWork saved[AUX_WORK_SLOTS];
    const unsigned int speed_now = ai_speed;
    int i;
    SKIES_STATE_VALUE(state, ai_callback);
    SKIES_STATE_VALUE(state, ai_due);
    SKIES_STATE_VALUE(state, ai_posted);
    SKIES_STATE_VALUE(state, ai_fast_running);
    SKIES_STATE_VALUE(state, ai_fast_next);
    SKIES_STATE_VALUE(state, ai_speed);
    SKIES_STATE_VALUE(state, ai_anchor_virtual);
    SKIES_STATE_VALUE(state, ai_anchor_audio);
    if (skies_state_loading(state)) {
        skies_ai_speed(speed_now); /* fast-forward is the player's, not the state's */
    }
    SKIES_STATE_VALUE(state, dsp_task);
    SKIES_STATE_VALUE(state, dsp_awaiting_token);
    SKIES_STATE_VALUE(state, arq_chunk_size);
    memcpy(saved, aux_works, sizeof(saved));
    skies_state_local(state, "aux slots", saved, sizeof(saved));
    for (i = 0; i < AUX_WORK_SLOTS; i++) {
        if (skies_state_loading(state)) {
            const void *aux = skies_state_pointer(state, saved[i].aux);
            if (aux_works[i].aux != aux || aux_works[i].size != saved[i].size) {
                free(aux_works[i].work);
                aux_works[i] = (AuxWork){aux, saved[i].size != 0 ? calloc(1, saved[i].size) : NULL, saved[i].size};
            }
            skies_state_moved(state, saved[i].work, saved[i].size, aux_works[i].work);
        }
        if (saved[i].size != 0) {
            skies_state_bytes(state, "aux work", aux_works[i].work, saved[i].size);
        }
    }
    if (skies_state_loading(state) && !skies_fast()) {
        SDL_SetAtomicInt(&ai_due, 0);
        SDL_SetAtomicInt(&ai_posted, 0);
        skies_audio_output_flush();
    }
}
