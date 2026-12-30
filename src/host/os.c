/*
 * OS calls aurora does not provide (plan section 5.4): reporting and halting,
 * reset, sound mode, two CodeWarrior runtime helpers the game calls by address, and
 * the time base the game reads (with the --fast run mode's virtual clock).
 */

#include "platform.h"

#include "../features/savestate/save_state.h"
#include <dolphin/types.h>
#include <dolphin/gx/GXStruct.h>
#include <dolphin/os.h>

#include <stdio.h>

/* Aurora compiles its OSReport out (lib/dolphin/os/OSReport.cpp). */
void OSReport(const char *format, ...) {
    va_list args;
    va_start(args, format);
    skies_vlog(SKIES_LOG_INFO, "game", format, args);
    va_end(args);
}

/* OSFatal: retail paints the message over the screen and stops. */
void fn_80234444(GXColor foreground, GXColor background, const char *message) {
    (void)foreground;
    (void)background;
    skies_log(SKIES_LOG_FATAL, "game", "OSFatal: %s", message);
    skies_show_error(message);
    skies_exit(1);
}

/*
 * A soft reset restarts the game on the console. Restarting in place needs
 * overrides for boot_clear_static_data_band and the cache directory at 0x80800000 (milestone 3),
 * so for now it ends the session.
 */
void OSResetSystem(int reset, u32 reset_code, BOOL force_menu) {
    skies_log(SKIES_LOG_INFO, "game", "OSResetSystem(%d, 0x%X, %d): ending the session", reset, reset_code,
              force_menu);
    skies_exit(0);
}

/* PPCSync: the host has no instruction pipeline to drain. */
void fn_80231A18(void) {}

/* OSGetResetButtonState: the reset hotkey comes with the pad work (plan section 5.2). */
s32 fn_802368A8(void) { return 0; }

/* OSGetSoundMode / OSSetSoundMode. The console keeps the mode in SRAM; 1 is stereo. */
static u32 sound_mode = 1;

u32 fn_80237328(void) { return sound_mode; }

void fn_802373A8(u32 mode) { sound_mode = mode & 1; }

/*
 * __cvt_fp2unsigned, CodeWarrior's float-to-unsigned helper (porting rules,
 * "Weighted scrolling color conversion"): negative values give 0, values of 2^32
 * or more and NaN give 0xFFFFFFFF (the runtime's `bge` after an unordered compare),
 * and the rest truncate toward zero. A plain C cast is undefined outside that range.
 */
u32 fn_8025A1A4(float value) {
    double d = value;
    if (d < 0.0) {
        return 0;
    }
    if (!(d < 4294967296.0)) {
        return 0xFFFFFFFFu;
    }
    if (d < 2147483648.0) {
        return (u32)(s32)d;
    }
    return (u32)(s32)(d - 2147483648.0) + 0x80000000u;
}

/*
 * The time base. The game's OSGetTime and OSGetTick calls reach these through the
 * prelude's rename (src/prelude/skies_prelude.h). Normally they are aurora's clock.
 *
 * Under --fast the whole session runs on one virtual clock instead, in the console's
 * timer ticks (bus clock / 4, 40.5 MHz). It starts at a fixed time and moves only
 * when the VI layer advances it by a field as the game waits for a retrace
 * (src/host/vi.c); the AI DMA interrupts (src/host/audio.c) and the OS
 * alarms (src/host/interrupts.c) follow it. Nothing the game sees then depends
 * on the host's speed, so a run with the same --press script repeats exactly,
 * including the battle RNG seeded from OSGetTick (battle_mode_state_machine).
 */

/* 2003-01-01 00:00:00 UTC, 1096 days after the GameCube epoch. */
#define FAST_EPOCH ((OSTime)1096 * 86400 * OS_TIMER_CLOCK)

static BOOL fast;
static OSTime fast_time = FAST_EPOCH;

void skies_fast_enable(void) { fast = TRUE; }

int skies_fast(void) { return fast; }

/* --retail-disc-polls (src/sdk/dvd.c, wait_busy): a poll of a busy read moves the --fast
 * clock only when it is a spin, as a question costs nothing on the console. Off by
 * default, because it moves loads by a frame or two and so every recording made without
 * it would replay differently. */
static BOOL retail_disc_polls;

void skies_retail_disc_polls_enable(void) { retail_disc_polls = TRUE; }

int skies_retail_disc_polls(void) { return retail_disc_polls; }

unsigned long long skies_fast_time(void) { return (unsigned long long)fast_time; }

void skies_fast_advance(unsigned long long ticks) { fast_time += (OSTime)ticks; }

/* A loaded save state's clock goes on from where it was saved, though the host's did not. */
static OSTime state_offset;

OSTime skies_os_get_time(void) { return fast ? fast_time : OSGetTime() + state_offset; }

/* The date and time for the player: a save after an old state was loaded is still made today. */
OSTime skies_os_get_date_time(void) { return fast ? fast_time : OSGetTime(); }

OSTick skies_os_get_tick(void) { return (OSTick)skies_os_get_time(); }

/* Save states (src/features/savestate): the clock and the sound mode. */
void skies_state_os(SkiesState *state) {
    OSTime now = skies_os_get_time();
    skies_state_local(state, "now", &now, sizeof(now));
    SKIES_STATE_VALUE(state, sound_mode);
    if (skies_state_loading(state)) {
        fast_time = now;
        state_offset = now - OSGetTime();
    }
}
