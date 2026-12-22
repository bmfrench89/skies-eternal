/*
 * controller: reading the controllers each frame.
 *
 * controller_read_pads reads the four pads and runs the rumble's timed stop, and
 * controller_update_directions turns the result into the game's pad records (pad_records, the
 * table pad_record_table): the active pad's snapshot, the main stick as d-pad bits,
 * the pressed and released edges. controller_stick_magnitude, controller_stick_angle and controller_stick_degrees give a
 * stick's magnitude and direction. controller_choose_active_pad chooses the active pad (the first
 * one connected) and controller_reset_module resets the module.
 */

typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

#include "pad_record.h"

typedef struct PadStatus {
    u16 button;
    s8 stickX;
    s8 stickY;
    s8 substickX;
    s8 substickY;
    u8 triggerLeft;
    u8 triggerRight;
    u8 analogA;
    u8 analogB;
    s8 err;
    u8 pad_0B;
} PadStatus;

typedef struct RumbleState {
    s32 active_00;
    s32 enabled_04;
    s32 accum_08;
    s32 flag_0C;
    u32 start_10;
    u32 duration_14;
    s32 level_18;
} RumbleState;

typedef struct ControllerStopMotorAndResetController {
    unsigned char data[0xA];
    s8 error;
} ControllerStopMotorAndResetController;

typedef struct ControllerChooseActivePadController {
    u16 buttons;
    u16 previousButtons;
    u16 pressedButtons;
    u16 releasedButtons;
    u16 analogState;
    s8 error;
    u8 port;
} ControllerChooseActivePadController;

_Static_assert(sizeof(PadStatus) == 0xC, "PADStatus is 12 bytes");
_Static_assert(sizeof(PadRecord) == 0x1C, "pad record is 0x1C bytes");
_Static_assert(sizeof(RumbleState) == 0x1C, "rumble state is 0x1C bytes");

extern u32 button_action_masks_default[];
extern s32 rumble_level_strengths[];
extern u8 event_flag_bits[];
extern u32 button_action_masks[];
extern s8 pad_button_hold_frames[][12];
extern PadRecord pad_active_copy;
extern RumbleState rumble_state;
extern PadStatus pad_status_buffers[][4];
extern PadRecord pad_active_raw_copy;
extern s32 stick_input_locked;
extern s32 active_pad_index;
extern u32 stick_direction_previous;
extern s32 pad_swap_start_z;
extern PadStatus *pad_status_previous;
extern PadStatus *pad_status_current;
extern s32 active_pad_choice_locked;

extern u32 OSGetTick(void);
extern void fn_8023FAC4(PadStatus *status);
extern s32 fn_80240430(u32 mask);
extern s32 fn_80240530(u32 mask);
extern void fn_80240634(void);
extern u32 fn_8024084C(PadStatus *status);
extern void fn_80240BF8(u32 channel, u32 command);
extern double fn_802629B0(double y, double x);
extern f32 math_signed_sqrt(double value);
extern void *memcpy(void *destination, const void *source, u32 size);
extern void *memset(void *destination, int value, u32 size);

void controller_read_pads(void);
void controller_store_flag_word(s32 value);
void controller_stop_motor_and_reset(void);
void controller_clear_state(void);
f32 controller_stick_magnitude(s32 index, s32 dead_zone);
s32 controller_stick_angle(s32 index, s32 dead_zone);
f32 controller_stick_degrees(s32 index, s32 dead_zone);
void controller_update_directions(void);
s32 controller_choose_active_pad(void);
void controller_reset_module(void);

/* --- 0x801D6E58: read the pads and rumble --- */

/*
 * Whole-function asm in the decomp, written from its C reference.
 * porting rules: "Assembly-owned replacement boundaries" (controller_read_pads, the input
 * boundary).
 *
 * Swaps the current and previous PADStatus buffers, reads and clamps the pads, then
 * fills the four 0x1C-byte game records: held, not-held, pressed and released masks
 * (START and Z mirrored on pad 0 when pad_swap_start_z is set, except for the
 * START+B+X reset combo), the main stick scaled by 128/56 with Y inverted, the raw
 * C-stick, trigger R at +0x10 and L at +0x12. Pad 0 also runs the rumble duty cycle.
 * A pad that reports no controller is reset and its record zeroed.
 *
 * Retail converts the main stick through the GQR4 s8 fast casts (psq_l/psq_st). The
 * load is an exact s8 to float conversion; the store saturates to s8 and truncates
 * toward zero, as below.
 */

/* psq_st through an s8 GQR: saturate, then truncate toward zero. */
static s8 to_s8(f32 value)
{
    if (!(value > -128.0f)) {
        return value != value ? 0 : -128;
    }
    if (value >= 127.0f) {
        return 127;
    }
    return (s8)(s32)value;
}

static u32 mirror_start_z(u32 buttons)
{
    if (buttons & 0x1000) {
        return buttons | 0x10;
    }
    if (buttons & 0x10) {
        return buttons | 0x1000;
    }
    return buttons;
}

static void stop_rumble(RumbleState *rumble)
{
    rumble->duration_14 = 0;
    rumble->enabled_04 = 0;
    rumble->accum_08 = 0;
    rumble->flag_0C = 0;
    rumble->start_10 = 0;
    rumble->duration_14 = 0;
    rumble->level_18 = 0;
}

/*
 * controller_read_pads: reads the four pads once a frame and updates the game's pad records and rumble.
 *
 * Game: all controller input: buttons held, pressed and released, the main stick and C-stick,
 *   the triggers, and the controller's rumble.
 * In: none (reads PADRead through aurora; pad_swap_start_z swaps START and Z on pad 0).
 * Out: nothing.
 * Side effects: swaps the current and previous PADStatus buffers; fills four 0x1C-byte records
 *   (held, not-held, pressed, released masks; stick scaled by 128/56 with Y inverted; C-stick;
 *   R at +0x10, L at +0x12); zeroes the record of a pad with no controller; runs pad 0's rumble
 *   duty cycle. controller_update_directions then derives directions and repeats from these records.
 * Confirmed: written from the C reference as the game's pad boundary
 *   (the development notes 5.2); every route and recorded session drives the game through it
 *   (inferred: it is the only PADRead caller named in the plan).
 */
void controller_read_pads(void)
{
    PadStatus *swap = pad_status_previous;
    PadStatus *current;
    PadStatus *previous;
    RumbleState *rumble = &rumble_state;
    u32 *options = (u32 *)(event_flag_bits + 0x164);
    u32 connected;
    s32 i;

    pad_status_previous = pad_status_current;
    pad_status_current = swap;
    connected = fn_8024084C(swap);
    fn_8023FAC4(pad_status_current);
    current = pad_status_current;
    previous = pad_status_previous;

    for (i = 0; i < 4; i++, current++, previous++) {
        PadRecord *record = &pad_records[i];
        f32 x;
        f32 y;

        if (current->err != 0) {
            if (current->err == -1) {
                fn_80240430(0x80000000u >> i);
                memset(record, 0, sizeof(*record));
            }
            continue;
        }

        record->held = current->button;
        record->not_held = ~record->held;
        record->pressed = (u16)(current->button & (previous->button ^ current->button));
        record->released = (u16)(previous->button & (previous->button ^ current->button));
        if (pad_swap_start_z != 0 && i == 0 && record->held != 0x1600) {
            record->held = mirror_start_z(record->held);
            record->not_held = mirror_start_z(record->not_held);
            record->pressed = mirror_start_z(record->pressed);
            record->released = mirror_start_z(record->released);
        }

        x = 128.0f * ((f32)current->stickX / 56.0f);
        y = 128.0f * (((f32)current->stickY * -1.0f) / 56.0f);
        record->stick_x = to_s8(x);
        record->stick_y = to_s8(y);
        record->substick_x = current->substickX;
        record->substick_y = current->substickY;
        record->trigger_left = current->triggerLeft;
        record->trigger_right = current->triggerRight;

        if (i != 0) {
            continue;
        }
        if (connected & 0x80000000u) {
            s32 pulse = 0;

            *options |= 0x1000;
            rumble->active_00 = 1;
            if (rumble->enabled_04 != 0) {
                if (rumble->duration_14 != 0) {
                    if (OSGetTick() - rumble->start_10 >= rumble->duration_14) {
                        fn_80240BF8(0, 0);
                        stop_rumble(rumble);
                    } else {
                        pulse = 1;
                    }
                } else {
                    pulse = 1;
                }
            }
            if (pulse) {
                s32 strength = rumble_level_strengths[rumble->level_18];

                rumble->accum_08 += strength * strength;
                if (rumble->accum_08 >= 0xE10) {
                    rumble->accum_08 = 0;
                    fn_80240BF8(0, 1);
                } else {
                    fn_80240BF8(0, 0);
                }
            }
        } else {
            *options &= ~0x1000u;
            rumble->active_00 = 0;
        }
    }
}

/* --- 0x801D71BC: store the word pad_swap_start_z --- */

void controller_store_flag_word(s32 value) {
    pad_swap_start_z = value;
}

/* --- 0x801D71C4: stop pad 0's motor and reset the pads, waiting for the reset to finish --- */

void controller_stop_motor_and_reset(void) {
    s32 status;

    fn_80240BF8(0, 2);
    do {
        status = fn_80240530(0x80000000);
        if (status == 0) {
            fn_8024084C((*(ControllerStopMotorAndResetController * *)&pad_status_current));
            if ((*(ControllerStopMotorAndResetController * *)&pad_status_current)->error == -1) {
                status = 1;
            }
        }
    } while (status == 0);
}

/* --- 0x801D722C: clear the controller state --- */

/* The controller module's private state, held together in one section base by
 * retail (translation-unit-local objects). The split exports them as global
 * symbols for the neighbouring controller functions. */

/* Matching-only emission-order aid: the retail unit places the controller
 * state before the repeat table because earlier functions of the unit touch
 * it first; the selector drops this helper's text. */
u8 *controller_clear_state_state(void)
{
    return ((u8 *)&rumble_state);
}

void controller_clear_state(void)
{
    fn_80240634();
    memset(((u8 *)&pad_records), 0, sizeof(u8[0x70]));
    pad_status_current = pad_status_buffers[0];
    pad_status_previous = pad_status_buffers[1];
    fn_8024084C(pad_status_buffers[0]);
    memcpy(pad_status_previous, pad_status_current, sizeof(pad_status_buffers[0]));
    memset(((u8 *)&rumble_state), 0, sizeof(u8[0x1C]));
}

/* --- 0x801D72A0: stick magnitude of a pad record --- */

/*
 * Whole-function asm in the decomp, written from its C reference and the
 * arithmetic of the asm. `pad_record_table` is the host table of six pad-record pointers
 * its C readers declare (config/retail_data.json); the records keep the retail
 * 0x1C-byte layout, stick s16 x/y at +0x14/+0x16.
 * porting rules: "Assembly-owned replacement boundaries" (controller_stick_magnitude) (see
 * the development notes).
 *
 * With a positive `dead_zone` and both |x| and |y| below it, returns 0.0. Otherwise
 * returns math_signed_sqrt(x * x + y * y), where retail stores the 32-bit sum as a halfword
 * and reloads it through the GQR5 s16 fast cast (psq_l): the sum is truncated to 16
 * bits and sign-extended, then converted exactly, as below.
 */

f32 controller_stick_magnitude(s32 index, s32 dead_zone)
{
    PadRecord *pad = pad_record_table[index];
    s32 x;
    s32 y;
    s16 length_squared;

    if (dead_zone > 0) {
        x = pad->stick_x;
        if (x < 0) {
            x = -x;
        }
        if (x < dead_zone) {
            y = pad->stick_y;
            if (y < 0) {
                y = -y;
            }
            if (y < dead_zone) {
                return 0.0f;
            }
        }
    }

    x = pad->stick_x;
    y = pad->stick_y;
    length_squared = (s16)(x * x + y * y);
    return math_signed_sqrt((f32)length_squared);
}

/* --- 0x801D732C: stick direction as a 16-bit angle --- */

/*
 * Whole-function asm in the decomp, written from its C reference and the
 * arithmetic of the asm. `pad_record_table` is the host table of six pad-record pointers
 * its C readers declare (config/retail_data.json); the records keep the retail
 * 0x1C-byte layout, stick s16 x/y at +0x14/+0x16. The return is the full int of
 * retail r3 (-1, -2, or the angle in 0..0xFFFF); the decomp declares it unsigned
 * short, its one caller (field_ship_steering_step, also asm-owned) compares the word with -1 and
 * -2.
 * porting rules: "Assembly-owned replacement boundaries" (controller_stick_angle) (see
 * the development notes).
 *
 * Returns -1 when the stick is at rest (x and y both 0) or the input lock
 * `stick_input_locked` is set, -2 when |x| and |y| are both below `dead_zone`, otherwise
 * (u16)((s32)((f32)atan2(x, y) * 10430.381f) - 0x8000): fn_802629B0 takes x first,
 * its double result is rounded to single, multiplied in single precision and
 * truncated toward zero (fctiwz). Retail converts x and y through the GQR5 s16 fast
 * cast (psq_l), an exact conversion.
 */

s32 controller_stick_angle(s32 index, s32 dead_zone)
{
    PadRecord *pad = pad_record_table[index];
    s16 x = pad->stick_x;
    s16 y;
    s32 magnitude;
    f32 angle;

    if ((x == 0 && pad->stick_y == 0) || stick_input_locked != 0) {
        return -1;
    }

    y = pad->stick_y;
    magnitude = x < 0 ? -x : x;
    if (magnitude < dead_zone) {
        magnitude = y < 0 ? -y : y;
        if (magnitude < dead_zone) {
            return -2;
        }
    }

    angle = (f32)fn_802629B0((f32)x, (f32)y);
    return (u16)((s32)(10430.381f * angle) - 0x8000);
}

/* --- 0x801D73F0: stick direction in degrees --- */

/*
 * Whole-function asm in the decomp, written from its C reference and the
 * arithmetic of the asm. `pad_record_table` is the host table of six pad-record pointers
 * its C readers declare (config/retail_data.json); the records keep the retail
 * 0x1C-byte layout, stick s16 x/y at +0x14/+0x16.
 * porting rules: "Assembly-owned replacement boundaries" (controller_stick_degrees) (see
 * the development notes).
 *
 * Classifies the stick as controller_stick_angle does: -1.0 at rest or under the input lock
 * `stick_input_locked`, -2.0 inside the dead zone, otherwise the u16 angle
 * (s32)((f32)atan2(x, y) * 10430.381f) - 0x8000 (truncated toward zero, masked to 16
 * bits) converted to float and multiplied by 360 / 65536 in single precision (0.0 up
 * to 359.99 degrees). Retail converts x and y through the GQR5 s16 fast cast
 * (psq_l), an exact conversion, and the angle through the 0x43300000 bias, which is
 * exact for 0..0xFFFF.
 */

f32 controller_stick_degrees(s32 index, s32 dead_zone)
{
    PadRecord *pad = pad_record_table[index];
    s16 x = pad->stick_x;
    s16 y;
    s32 magnitude;
    f32 angle;
    u16 word;

    if ((x == 0 && pad->stick_y == 0) || stick_input_locked != 0) {
        return -1.0f;
    }

    y = pad->stick_y;
    magnitude = x < 0 ? -x : x;
    if (magnitude < dead_zone) {
        magnitude = y < 0 ? -y : y;
        if (magnitude < dead_zone) {
            return -2.0f;
        }
    }

    angle = (f32)fn_802629B0((f32)x, (f32)y);
    word = (u16)((s32)(10430.381f * angle) - 0x8000);
    return 0.005493164f * (f32)(s32)word;
}

/* --- 0x801D74FC: pad directions, repeats and pad table --- */

/* Per-frame pad post-processing: points the pad table at the four game pad
 * records, snapshots the active pad, turns a deflected main stick into
 * d-pad direction bits (1 left, 2 right, 4 down, 8 up) or a held d-pad into
 * stick values, updates the per-button repeat counters and finally points
 * table entry 0 at a snapshot of the active pad. With --camera-control (an addition, off
 * by default) the D-pad is not made the stick on foot, where it zooms the camera. */

/* skies: --camera-control (src/features/camera/camera_control.c), off by default. */
extern int skies_camera_control(void);
extern int skies_camera_control_dpad(unsigned int held);

void controller_update_directions(void)
{
    int dpad_kept;
    PadRecord *pad;
    u32 direction;
    u32 held;
    u32 mask;
    s8 *count;
    s32 n;
    s32 i;

    ((PadRecord * *)&pad_record_table)[0] = &((PadRecord *)&pad_records)[0];
    ((PadRecord * *)&pad_record_table)[1] = &((PadRecord *)&pad_records)[1];
    ((PadRecord * *)&pad_record_table)[2] = &((PadRecord *)&pad_records)[2];
    ((PadRecord * *)&pad_record_table)[3] = &((PadRecord *)&pad_records)[3];
    memcpy(&pad_active_raw_copy, ((PadRecord * *)&pad_record_table)[active_pad_index], sizeof(PadRecord));
    ((PadRecord * *)&pad_record_table)[5] = &pad_active_raw_copy;

    direction = 0;
    pad = ((PadRecord * *)&pad_record_table)[active_pad_index];
    /* skies: --camera-control: on foot the D-pad zooms and is not made the stick
     * (src/features/camera/camera_control.c). */
    dpad_kept = skies_camera_control() && skies_camera_control_dpad(pad->held);
    if (pad->stick_x != 0 || pad->stick_y != 0) {
        if ((pad->stick_x < 0 ? -pad->stick_x : pad->stick_x) > 0x40) {
            /* 1 when pushed left, 2 when pushed right. */
            direction = (pad->stick_x >> 31) + 2;
        }
        if ((pad->stick_y < 0 ? -pad->stick_y : pad->stick_y) > 0x40) {
            direction |= pad->stick_y < 0 ? 8 : 4;
        }
    } else if (!dpad_kept) {
        if (pad->stick_x == 0) {
            if (pad->held & 2) {
                pad->stick_x = 0x7F;
            } else if (pad->held & 1) {
                pad->stick_x = -0x80;
            }
        }
        if (pad->stick_y == 0) {
            if (pad->held & 8) {
                pad->stick_y = -0x80;
            } else if (pad->held & 4) {
                pad->stick_y = 0x7F;
            }
            if (pad->stick_x != 0 && pad->stick_y != 0) {
                pad->stick_x = pad->stick_x < 0 ? -0x5B : 0x5A;
                pad->stick_y = pad->stick_y < 0 ? -0x5B : 0x5A;
            }
        }
    }

    if (direction != 0) {
        pad->held &= 0xFFFFFFF0;
        pad->pressed &= 0xFFFFFFF0;
        pad->released &= 0xFFFFFFF0;
        pad->held |= direction;
        pad->not_held = ~pad->held;
        pad->pressed |= direction ^ (stick_direction_previous & direction);
        pad->released |= stick_direction_previous & ~direction;
    }
    stick_direction_previous = direction;

    i = 0;
    do {
        held = ((PadRecord * *)&pad_record_table)[i]->held;
        count = pad_button_hold_frames[i];
        n = 12;
        mask = 1;

        do {
            if (held & mask) {
                if (*count < 0x7F) {
                    (*count)++;
                }
            } else {
                *count = 0;
            }
            n--;
            mask <<= 1;
            count++;
        } while (n > 0);
        i++;
    } while (i < 4);

    memcpy(&pad_active_copy, ((PadRecord * *)&pad_record_table)[active_pad_index], sizeof(PadRecord));
    ((PadRecord * *)&pad_record_table)[0] = &pad_active_copy;
}

/* --- 0x801D77B8: choose the active pad: the first one connected --- */

s32 controller_choose_active_pad(void) {
    ControllerChooseActivePadController *controller;
    s32 index;

    if (active_pad_choice_locked != 0) {
        return 1;
    }

    active_pad_index = 0;
    controller = (*(ControllerChooseActivePadController * *)&pad_status_current);
    for (index = 0; index < 4; controller++, index++) {
        if (controller->error == 0) {
            active_pad_index = index;
            return 1;
        }
    }
    return 0;
}

/* --- 0x801D7810: reset the controller module --- */

void controller_reset_module(void) {
    u32 *source;
    u32 *destination;
    s32 count;

    active_pad_index = 0;
    active_pad_choice_locked = 1;
    source = button_action_masks_default;
    destination = button_action_masks;
    (*(s32 *)&stick_direction_previous) = 0;
    count = 5;
    while (--count >= 0) {
        destination[count] = source[count];
    }
    pad_swap_start_z = 0;
}
