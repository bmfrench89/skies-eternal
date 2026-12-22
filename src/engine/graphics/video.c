/*
 * video: the render mode, the frame's start and end, and the graphics-hang watchdog.
 *
 * video_pick_render_mode picks the render mode for the TV format (video_render_mode, copied into
 * video_render_mode_buffer) and video_give_render_mode gives it to GX. video_start_frame starts a frame's drawing
 * and video_end_frame ends it: it sends draw-sync token 0xB00B and waits for the token to
 * come back. video_retrace_callback, installed by video_install_watchdog as the retrace callback, counts
 * retraces meanwhile; when the graphics processor has not moved for two of them the
 * game reports why (video_report_hang), restarts GX on the same frame buffer (video_restart_gx)
 * and resets the FIFO pointers (video_reset_fifo_pointers). On the port aurora answers these SDK
 * calls and nothing hangs.
 */

#include "guest.h"

typedef unsigned int u32;

typedef unsigned char u8;
typedef unsigned short u16;
typedef float f32;
typedef signed int s32;
typedef unsigned long long u64;
typedef signed char s8;
typedef signed short s16;
typedef signed long long s64;
typedef double f64;

typedef struct GXRenderModeObj {
    u32 vi_tv_mode;
    u16 fb_width;
    u16 efb_height;
    u16 xfb_height;
    u16 vi_x_origin;
    u16 vi_y_origin;
    u16 vi_width;
    u16 vi_height;
    u32 xfb_mode;
    u8 field_rendering;
    u8 aa;
    u8 sample_pattern[12][2];
    u8 v_filter[7];
} GXRenderModeObj;

typedef struct CallbackState {
    u32 word0;
    u32 word1;
    u32 word2;
    u32 word3;
    u32 word4;
    u16 half5;
    u8 byte6;
} CallbackState;

typedef struct CalendarTime {
    u32 second;
    u32 minute;
    u32 hour;
    u32 month_day;
    u32 month;
    u32 year;
    u32 week_day;
    u32 year_day;
    u32 millisecond;
    u32 microsecond;
} CalendarTime;

extern const char video_constants[];
extern char video_fifo_message[];
extern char video_retrace_message[];
extern const char video_restart_message[];
extern char video_end_frame_message[];
extern const char video_watchdog_message1[];
extern const char video_watchdog_message2[];
extern GXRenderModeObj pal_render_mode;
extern GXRenderModeObj ntsc_render_mode;
extern GXRenderModeObj mpal_render_mode;
extern GXRenderModeObj video_render_mode_buffer;
extern s32 devkit_report_enabled;
extern u32 gpu_stall_retrace_count;
extern u32 video_retrace_last_token;
extern u32 video_end_wait_retraces;
extern void *video_next_framebuffer;
extern void *framebuffer_1;
extern void *framebuffer_0;
extern GXRenderModeObj *video_render_mode;

extern void GXInit(void *base, u32 size);
extern void GXInitFifoBase(void* fifo, void* base, u32 size);
extern void GXSetCPUFifo(void* fifo);
extern void GXSetGPFifo(void* fifo);
extern u64 OSGetTime(void);
extern void OSReport(const char *format, ...);
extern s32 VIGetTvFormat(void);
extern void boot_report_fatal_error(const char *file, s32 line, const char *format, ...);
extern void fn_8023877C(u64 time, CalendarTime *calendar);
extern void *fn_8023DC88(void *value);
extern void fn_8023E460(void);
extern void fn_8023E928(GXRenderModeObj *mode);
extern void fn_8023F4E4(void);
extern void fn_8023F614(void *object);
extern void* fn_8023F680(void);
extern void fn_8024C5F0(void* fifo, u32 arg0, u32 arg1);
extern void fn_8024C980(u8* active, u8* bp, u8* cp, u8* xf, u8* vcache);
extern u32 fn_8024C9D0(void *fifo);
extern u32 fn_8024C9D8(void *fifo);
extern void* fn_8024CC24(void);
extern u32 fn_8024CC34(void);
extern void fn_8024DA8C(void);
extern void fn_8024DEA8(void);
extern void fn_8024DF5C(u32 value);
extern u32 fn_8024E014(void);
extern void fn_8024E020(void);
extern void fn_8024E788(GXRenderModeObj *mode, GXRenderModeObj *xfb, unsigned short arg2, unsigned short arg3);
extern void fn_8024E8A8(u32 x, u32 y, u32 width, u32 height);
extern void fn_8024E9C8(u16 width, u16 height);
extern f32 fn_8024EBE8(u16 efb_height, u16 xfb_height);
extern void fn_8024EE20(f32 y_scale);
extern void fn_8024EF50(u8 aa, u8 sample_pattern[12][2], u8 vf, u8 v_filter[7]);
extern void fn_80250850(void);
extern void fn_80252390(f32 x, f32 y, f32 width, f32 height, f32 near_z, f32 far_z);
extern void fn_802523B4(u32 x, u32 y, u32 width, u32 height);
extern void fn_80252530(u32 performance_0, u32 performance_1);
extern void fn_80252D78(void);
extern void fn_80252D88(u32 *transform_wait_input, u32 *transform_wait_output, u32 *rasterizer_busy, u32 *clock_count);

void video_show_frame(void);
void video_give_render_mode(void);
void video_pick_render_mode(void);
void video_reset_fifo_pointers(u32 high_water_mark, u32 low_water_mark);
void video_retrace_callback(void);
void video_restart_gx(void);
void video_report_hang(void);
void video_end_frame(void);
void video_start_frame(void);
void video_install_watchdog(void);

/* --- 0x801D1AE8: show the frame buffer and wait for the retrace --- */

void video_show_frame(void) {
    fn_8023F614(video_next_framebuffer);
    fn_8023F4E4();
    fn_8023E460();
    if (video_render_mode->vi_tv_mode & 1) {
        fn_8023E460();
    }
}

/* --- 0x801D1B28: give the render mode to GX --- */

void video_give_render_mode(void) {
    if (video_render_mode->field_rendering == 0) {
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 width = (f32)video_render_mode->fb_width;
        f32 height = (f32)video_render_mode->efb_height;
        f32 near_z = 0.0f;
        f32 far_z = 1.0f;
        fn_80252390(x, y, width, height, near_z, far_z);
    }
    fn_802523B4(0, 0, video_render_mode->fb_width,
                video_render_mode->efb_height);
    fn_8024E8A8(0, 0, video_render_mode->fb_width,
                video_render_mode->efb_height);
    fn_8024E9C8(video_render_mode->fb_width,
                video_render_mode->xfb_height);
    fn_8024EE20(fn_8024EBE8(video_render_mode->efb_height,
                            video_render_mode->xfb_height));
    fn_8024EF50(video_render_mode->aa, video_render_mode->sample_pattern, 1,
                video_render_mode->v_filter);
}

/* --- 0x801D1C04: pick the render mode for the TV format --- */

/*
 * Departure from the decomp:
 * the six format names it reads at video_constants + 0x24 (in lbl_802C41F8, which keeps
 * retail layout in the retail image) are 4-byte retail addresses, which are their guest
 * addresses (guest.h); the decomp's `const char *` view read 8 bytes per name. They are
 * read as GuestPtr and passed through HOST().
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Reports the TV format's name when devkit_report_enabled is set, picks the render mode for
 * NTSC, PAL or MPAL (else reports an invalid format), copies it into video_render_mode_buffer with
 * fn_8024E788 and configures GX with it (fn_8023E928).
 */

void video_pick_render_mode(void) {
    const char *base;
    const char *formats[6];
    s32 format;

    base = video_constants;
    formats[0] = HOST(*(const GuestPtr *)(base + 0x24));
    formats[1] = HOST(*(const GuestPtr *)(base + 0x28));
    formats[2] = HOST(*(const GuestPtr *)(base + 0x2C));
    formats[3] = HOST(*(const GuestPtr *)(base + 0x30));
    formats[4] = HOST(*(const GuestPtr *)(base + 0x34));
    formats[5] = HOST(*(const GuestPtr *)(base + 0x38));

    format = VIGetTvFormat();
    if (devkit_report_enabled != 0) {
        OSReport(base + 0x3C, formats[format]);
    }

    switch (format) {
    case 0:
        video_render_mode = (GXRenderModeObj *)&ntsc_render_mode;
        break;
    case 2:
        video_render_mode = (GXRenderModeObj *)&mpal_render_mode;
        break;
    case 1:
        video_render_mode = &pal_render_mode;
        break;
    default:
        video_render_mode = 0;
        boot_report_fatal_error(base + 0x4C, 0x28B, base + 0x58);
        break;
    }

    fn_8024E788(video_render_mode, &video_render_mode_buffer, 0, 0);
    video_render_mode = &video_render_mode_buffer;
    fn_8023E928(video_render_mode);
}

/* --- 0x801D1D2C: reset the FIFO read and write pointers --- */

void video_reset_fifo_pointers(u32 high_water_mark, u32 low_water_mark) {
    char fifo[0x80];
    void* base;
    void* current;

    base = fn_8023F680();
    fn_8024E020();
    current = fn_8024CC24();
    GXInitFifoBase(fifo, base, 0x10000);
    GXSetCPUFifo(fifo);
    GXSetGPFifo(fifo);
    fn_8024C5F0(current, high_water_mark, low_water_mark);
    GXSetCPUFifo(current);
    GXSetGPFifo(current);

    if (devkit_report_enabled != 0) {
        OSReport(video_fifo_message, high_water_mark, low_water_mark);
    }
}

/* --- 0x801D1DE0: retrace callback: count a stalled graphics processor --- */

void video_retrace_callback(void) {
    u8 active;
    u8 bp;
    CallbackState state;
    u32 token;

    state.word0 = ((const CallbackState *)video_constants)->word0;
    state.word1 = ((const CallbackState *)video_constants)->word1;
    state.word2 = ((const CallbackState *)video_constants)->word2;
    state.word3 = ((const CallbackState *)video_constants)->word3;
    state.word4 = ((const CallbackState *)video_constants)->word4;
    state.half5 = ((const CallbackState *)video_constants)->half5;
    state.byte6 = ((const CallbackState *)video_constants)->byte6;
    video_end_wait_retraces++;

    fn_8024C980(&active, &bp, &bp, &bp, &bp);
    token = fn_8024CC34();

    if (active != 0 && token == video_retrace_last_token) {
        gpu_stall_retrace_count++;
        if (gpu_stall_retrace_count >= 2) {
            if (devkit_report_enabled != 0) {
                OSReport(video_retrace_message, &state);
            }
            video_report_hang();
            for (;;) {}
        }
    } else {
        video_retrace_last_token = token;
        gpu_stall_retrace_count = 0;
    }
}

/* --- 0x801D1ED4: restart GX after a hang --- */

/* skies: GXWGFifo is skies_fifo_*() */

void video_restart_gx(void) {
    char fifo[0x80];
    void *current_fifo;
    u32 current_base;
    u32 current_size;
    void *base;

    base = fn_8023F680();
    if (base == framebuffer_0) {
        video_next_framebuffer = framebuffer_0;
    } else {
        video_next_framebuffer = framebuffer_1;
    }

    current_fifo = fn_8024CC24();
    current_base = fn_8024C9D0(current_fifo);
    current_size = fn_8024C9D8(current_fifo);
    fn_8023E460();
    fn_8024DEA8();
    GXInitFifoBase(&fifo, base, 0x10000);
    GXSetCPUFifo(&fifo);
    GXSetGPFifo(&fifo);
    video_pick_render_mode();
    GXInit((void *)(__INTPTR_TYPE__)current_base, current_size);

    if (video_render_mode->field_rendering == 0) {
        f32 x = 0.0f;
        f32 y = 0.0f;
        f32 width = (f32)video_render_mode->fb_width;
        f32 height = (f32)video_render_mode->efb_height;
        f32 near_z = 0.0f;
        f32 far_z = 1.0f;
        fn_80252390(x, y, width, height, near_z, far_z);
    }
    fn_802523B4(0, 0, video_render_mode->fb_width,
                video_render_mode->efb_height);
    fn_8024E8A8(0, 0, video_render_mode->fb_width,
                video_render_mode->efb_height);
    fn_8024E9C8(video_render_mode->fb_width,
                video_render_mode->xfb_height);
    fn_8024EE20(fn_8024EBE8(video_render_mode->efb_height,
                            video_render_mode->xfb_height));
    fn_8024EF50(video_render_mode->aa, video_render_mode->sample_pattern, 1,
                video_render_mode->v_filter);

    fn_8023F614(video_next_framebuffer);
    fn_8023F4E4();
    fn_8023E460();
    if (video_render_mode->vi_tv_mode & 1) {
        fn_8023E460();
    }

    fn_80252530(0x23, 0x16);
    skies_fifo_u8((unsigned char)(0x61));
    skies_fifo_u32((unsigned int)(0x2402C004));
    skies_fifo_u8((unsigned char)(0x61));
    skies_fifo_u32((unsigned int)(0x23000020));
    skies_fifo_u8((unsigned char)(0x10));
    skies_fifo_u16((unsigned short)(0));
    skies_fifo_u16((unsigned short)(0x1006));
    skies_fifo_u32((unsigned int)(0x84400));

    if (devkit_report_enabled != 0) {
        OSReport(video_restart_message);
    }
}

/* --- 0x801D20D8: report why the graphics processor hung --- */

void video_report_hang(void) {
    u32 transform_wait_output;
    u32 transform_wait_input;
    u32 clock_count;
    u32 rasterizer_busy;
    u32 old_transform_wait_output;
    u32 old_transform_wait_input;
    u32 old_clock_count;
    u32 old_rasterizer_busy;
    u8 cp;
    u8 xf;
    u8 active;
    const char *base;
    CalendarTime calendar;
    u32 transform_wait_output_same;
    u32 transform_wait_input_same;
    u32 clock_changed;
    u32 rasterizer_changed;
    u32 clock_diff;
    u32 rasterizer_diff;

    base = video_constants;
    fn_80252D88(&transform_wait_input, &transform_wait_output,
                &rasterizer_busy, &clock_count);
    fn_80252D88(&old_transform_wait_input, &old_transform_wait_output,
                &old_rasterizer_busy, &old_clock_count);

    transform_wait_output_same =
        transform_wait_output == old_transform_wait_output;
    transform_wait_input_same =
        transform_wait_input == old_transform_wait_input;
    clock_diff = old_clock_count - clock_count;
    clock_changed = clock_diff != 0;
    rasterizer_diff = old_rasterizer_busy - rasterizer_busy;
    rasterizer_changed = rasterizer_diff != 0;

    fn_8024C980(&active, &active, &cp, &xf, &active);

    if (devkit_report_enabled != 0) {
        fn_8023877C(OSGetTime(), &calendar);
        OSReport(base + 0x104, calendar.year, calendar.month + 1,
                 calendar.month_day, calendar.hour, calendar.minute,
                 calendar.second);
        OSReport(base + 0x144, cp, xf,
                 transform_wait_output_same, transform_wait_input_same,
                 clock_changed, rasterizer_changed);

        if (!transform_wait_input_same && clock_changed) {
            OSReport(base + 0x160);
        } else if (!transform_wait_output_same &&
                   transform_wait_input_same && clock_changed) {
            OSReport(base + 0x180);
        } else if (!xf && transform_wait_output_same &&
                   transform_wait_input_same && clock_changed) {
            OSReport(base + 0x1A8);
        } else if (cp && xf && transform_wait_output_same &&
                   transform_wait_input_same && clock_changed &&
                   rasterizer_changed) {
            OSReport(base + 0x1D0);
        } else {
            OSReport(base + 0x200);
        }
    }
}

/* --- 0x801D22CC: end the frame: wait for the draw-sync token --- */

void video_end_frame(void) {
    char fifo[0x80];
    void *base;
    void *current;
    int reinitialized;

    reinitialized = 0;
    video_end_wait_retraces = 0;
    fn_8024DF5C(0xB00B);
    goto poll;

    for (;;) {
        if (video_end_wait_retraces < 2) {
            goto poll;
        }

        if (devkit_report_enabled != 0) {
            OSReport(video_end_frame_message);
        }

        reinitialized = 1;
        video_report_hang();
        video_restart_gx();
        base = fn_8023F680();
        fn_8024E020();
        current = fn_8024CC24();
        GXInitFifoBase(fifo, base, 0x10000);
        GXSetCPUFifo(fifo);
        GXSetGPFifo(fifo);
        fn_8024C5F0(current, 0x3C000, 0x10000);
        GXSetCPUFifo(current);
        GXSetGPFifo(current);

        if (devkit_report_enabled != 0) {
            OSReport(video_fifo_message, 0x3C000, 0x10000);
        }

    poll:
        if ((fn_8024E014() & 0xFFFF) == 0xB00B || reinitialized != 0) {
            break;
        }
    }
}

/* --- 0x801D23E0: start the frame's drawing --- */

/*
 * Frame-start GX calls from the main loop: draw-sync token 0xFEEB
 * (fn_8024DF5C follows the GXSetDrawSync pattern), then three helpers.
 */
void video_start_frame(void) {
    fn_8024DF5C(0xFEEB);
    fn_80252D78();
    fn_8024DA8C();
    fn_80250850();
}

/* --- 0x801D2414: install the watchdog and the GX defaults --- */

/* skies: GXWGFifo is skies_fifo_*() */

void video_install_watchdog(void) {
    fn_8023DC88(video_retrace_callback);
    fn_80252530(0x23, 0x16);

    skies_fifo_u8((unsigned char)(0x61));
    skies_fifo_u32((unsigned int)(0x2402C004));
    skies_fifo_u8((unsigned char)(0x61));
    skies_fifo_u32((unsigned int)(0x23000020));
    skies_fifo_u8((unsigned char)(0x10));
    skies_fifo_u16((unsigned short)(0));
    skies_fifo_u16((unsigned short)(0x1006));
    skies_fifo_u32((unsigned int)(0x00084400));

    if (devkit_report_enabled != 0) {
        OSReport(video_watchdog_message1);
        OSReport(video_watchdog_message2);
        OSReport(video_watchdog_message1);
    }
}
