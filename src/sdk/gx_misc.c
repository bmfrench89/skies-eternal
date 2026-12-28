/*
 * GX calls aurora does not provide that have nothing to do on the host (plan
 * section 5.1). Aurora drains its command stream itself, so FIFO management, draw
 * sync and the performance counters reduce to bookkeeping.
 */

#include "../features/savestate/save_state.h"
#include "platform.h"

#include <dolphin/types.h>
#include <dolphin/gx/GXStruct.h>

#include <string.h>

/* GXInitFifoLimits */
void fn_8024C5F0(void *fifo, u32 high_water_mark, u32 low_water_mark) {
    (void)fifo;
    (void)high_water_mark;
    (void)low_water_mark;
}

/* GXGetFifoBase and GXGetFifoSize. Only the GPU-hang recovery in video_restart_gx asks,
 * and aurora's GXGetGPStatus never reports the overflow that leads there. */
u32 fn_8024C9D0(void *fifo) {
    (void)fifo;
    return 0;
}

u32 fn_8024C9D8(void *fifo) {
    (void)fifo;
    return 0;
}

/* GXGetOverflowCount */
u32 fn_8024CC34(void) { return 0; }

/* GXResetWriteGatherPipe */
void fn_8024DE74(void) {}

/* GXAbortFrame */
void fn_8024DEA8(void) {}

/* GXSetDrawSync / GXReadDrawSync. The token is "reached" at once, since every
 * command before it has been consumed by the time the CPU can ask. video_end_frame
 * sets 0xB00B and polls for it. */
static u32 draw_sync_token;

void fn_8024DF5C(u32 token) { draw_sync_token = token & 0xFFFF; }

u32 fn_8024E014(void) { return draw_sync_token; }

/* GXPeekARGB: reading the EFB back would need a GPU readback. Nothing on the boot
 * path depends on the value; screen_fx1_capture is the one caller. */
void fn_8024E228(int x_wide, int y_wide, u32 *color) {
    u16 x = (u16)x_wide; u16 y = (u16)y_wide; /* skies: narrowed on entry, as on PowerPC (decision 0013) */
    static int warned;
    if (!warned) {
        warned = 1;
        skies_log(SKIES_LOG_WARNING, "skies::gx", "GXPeekARGB(%u, %u) is not implemented; returning 0", x, y);
    }
    *color = 0;
}

/* GXGetYScaleFactor: the EFB-to-XFB vertical scale. The display copy is a no-op in
 * aurora, so the plain ratio is enough for the game's render-mode setup. */
float fn_8024EBE8(int efb_height_wide, int xfb_height_wide) {
    /* skies: narrowed on entry, as on PowerPC (decision 0013) */
    u16 efb_height = (u16)efb_height_wide; u16 xfb_height = (u16)xfb_height_wide;
    return (float)xfb_height / (float)efb_height;
}

/* GXGetLightAttnK. The game fills its light objects only through aurora's GXInitLight*
 * stand-ins (src/sdk/bridge_generated.c), so they hold aurora's layout
 * (lib/gx/gx.hpp GXLightObj_: colour, a0-a2, k0-k2, then the position), not the SDK's,
 * and aurora reads them back. Reading the SDK's words 7-9 gave the light's position:
 * chunk_draw_lights_behind_camera divides k by a constant and loads it, so the world map's storm walls
 * (fld_storm1_wall_task, lit alpha with spot attenuation) took k = (0, 0, 0.33) and faded to
 * nothing. Aurora defines GXGetLightAttnK (lib/dolphin/gx/GXGet.cpp) without a
 * prototype in its headers. */
void GXGetLightAttnK(const GXLightObj *light, float *k0, float *k1, float *k2);

/*
 * fn_8024F4D0: GXGetLightAttnK, the SDK form the game calls by address.
 *
 * Game: reads back a light's distance attenuation; chunk_draw_lights_behind_camera uses it for the lit alpha of
 *   the world map's cloud walls (the fldStorm1 objects, fld_storm1_wall_task).
 * In: the light object (filled by aurora's GXInitLight*, so in aurora's layout); three
 *   float outputs.
 * Out: nothing (k0, k1, k2 through the pointers).
 * Side effects: none.
 * Confirmed: a run of the world map against Dolphin: reading the SDK's words 7-9 gave the
 *   light's position, k became (0, 0, 0.33) and the cloud walls faded to nothing; Dolphin's
 *   light objects gave k0 = 0.0033. PR #68; the development notes, "A host stand-in that
 *   reads an SDK object".
 */
void fn_8024F4D0(const GXLightObj *light, float *k0, float *k1, float *k2) {
    GXGetLightAttnK(light, k0, k1, k2);
}

/* GXSetMisc */
void GXSetMisc(u32 token, u32 value) {
    (void)token;
    (void)value;
}

/* GXSetGPMetric, GXClearGPMetric and GXReadXfRasMetric: there are no GPU
 * performance counters; the debug report in video_report_hang reads zeros. */
void fn_80252530(u32 metric0, u32 metric1) {
    (void)metric0;
    (void)metric1;
}

void fn_80252D78(void) {}

void fn_80252D88(u32 *xf_wait_in, u32 *xf_wait_out, u32 *ras_busy, u32 *clocks) {
    *xf_wait_in = 0;
    *xf_wait_out = 0;
    *ras_busy = 0;
    *clocks = 0;
}

/* Save states (src/features/savestate). */
void skies_state_gx_misc(SkiesState *state) { SKIES_STATE_VALUE(state, draw_sync_token); }
