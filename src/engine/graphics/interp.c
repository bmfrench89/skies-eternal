/*
 * interp: values that move by themselves, a spring and the interpolation sets.
 *
 * A spring value (0x1C bytes) is pulled towards a target angle and damped each
 * step (spring_value_step). An interpolation set is a header and a run of 0x5C-byte
 * tracks, each moving one float somewhere else from a start to an end over the
 * set's duration, by a mode (linear, eased, a Bezier of two control values) and
 * with an optional decaying wave: interp_set_create makes a set, interp_track_setup sets a
 * track up, interp_set_start starts the set, interp_set_step steps it a frame
 * (interp_track_step one track), interp_track_value reads a track's value.
 *
 * The track and the set still have a type for each function that names other
 * fields of them.
 */

#include "guest.h"

typedef signed int s32;

typedef float f32;
typedef double f64;
typedef signed short s16;
typedef unsigned int u32;
typedef unsigned char u8;

typedef struct SpringValue {
    s32 enabled;
    f32 value;
    f32 velocity;
    f32 unused_c;
    f32 target;
    f32 duration;
    f32 damping;
} SpringValue;

typedef struct InterpSetHeader {
    s32 active_00;
    unsigned char pad_04[0x10];
    s16 count_14;
    unsigned char pad_16[2];
    GuestPtr records_18; /* the first 0x5C-byte track, at the header's +0x1C */
} InterpSetHeader;

typedef struct InterpTrackHead {
    s32 flags_00;
    u8 pad_04[4];
    f32 value_08;
    GuestPtr out_0c; /* f32 * */
    u8 pad_10[0x0C];
    f32 end_1c;
    u8 pad_20[0x3C];
} InterpTrackHead;

typedef struct InterpSet {
    u32 flags_00;
    u8 pad_04[2];
    s16 duration_06;
    f32 progress_08;
    f32 step_0c;
    u8 pad_10[4];
    s16 count_14;
    u8 pad_16[2];
    GuestPtr tracks_18; /* InterpTrackHead * */
} InterpSet;

typedef struct InterpTrack {
    s32 flags_00;
    s32 mode_04;
    f32 value_08;
    GuestPtr out_0c; /* f32 * */
    s32 delay_10;
    f32 delta_14;
    f32 start_18;
    f32 end_1c;
    f32 rate_20;
    f32 current_24;
    f32 base_28;
    f32 base_step_2c;
    f32 ctrl_a_30;
    f32 ctrl_a_step_34;
    f32 ctrl_b_38;
    f32 ctrl_b_step_3c;
    s32 wave_active_40;
    f32 wave_value_44;
    f32 wave_step_48;
    f32 wave_decay_4c;
    f32 wave_scale_50;
    f32 wave_amp_54;
    f32 wave_angle_58;
} InterpTrack;

typedef struct InterpTrackSetup {
    u32 active;
    u32 value4;
    f32 value8;
    u32 valueC;
    u32 value10;
    f32 value14;
    f32 value18;
    f32 value1C;
    f32 value20;
    unsigned char pad24[0x38];
} InterpTrackSetup;

typedef struct InterpSetTracks {
    unsigned char pad0[0x18];
    GuestPtr records; /* InterpTrackSetup * */
} InterpSetTracks;

typedef struct InterpWave {
    s32 flag_00;
    f32 field_04;
    f32 field_08;
    u8 pad_0C[0x04];
    f32 field_10;
    f32 field_14;
    f32 field_18;
} InterpWave;

typedef struct InterpTrackStart {
    s32 active_00;
    u8 pad_04[0x04];
    f32 start_08;
    u8 pad_0C[0x08];
    f32 previous_14;
    f32 current_18;
    f32 target_1C;
    f32 rate_20;
    f32 base_24;
    f32 value_28;
    f32 step_2C;
    f32 origin_30;
    f32 from_34;
    f32 delta_38;
    f32 speed_3C;
    InterpWave bounce_40;
} InterpTrackStart;

typedef struct InterpSetStart {
    s32 playing_00;
    u8 pad_04[0x02];
    s16 frames_06;
    f32 time_08;
    f32 scale_0C;
    u8 pad_10[0x04];
    s16 count_14;
    GuestPtr tracks_18; /* InterpTrackStart * */
} InterpSetStart;

_Static_assert(__builtin_offsetof(InterpSetHeader, count_14) == 0x14, "the track count is retail +0x14");
_Static_assert(__builtin_offsetof(InterpSetHeader, records_18) == 0x18, "the tracks word is retail +0x18");
_Static_assert(sizeof(InterpSetHeader) == 0x1C, "the set header is retail 0x1C bytes");
_Static_assert(__builtin_offsetof(InterpTrackHead, out_0c) == 0x0C, "the track's output is retail +0x0C");
_Static_assert(__builtin_offsetof(InterpTrackHead, end_1c) == 0x1C, "the track's end value is retail +0x1C");
_Static_assert(sizeof(InterpTrackHead) == 0x5C, "tracks are retail 0x5C bytes");
_Static_assert(__builtin_offsetof(InterpSet, count_14) == 0x14, "the track count is retail +0x14");
_Static_assert(__builtin_offsetof(InterpSet, tracks_18) == 0x18, "the tracks word is retail +0x18");
_Static_assert(sizeof(InterpSet) == 0x1C, "the set header is retail 0x1C bytes");
_Static_assert(__builtin_offsetof(InterpTrack, out_0c) == 0x0C, "the track's output is retail +0x0C");
_Static_assert(__builtin_offsetof(InterpTrack, delay_10) == 0x10, "the track's delay is retail +0x10");
_Static_assert(__builtin_offsetof(InterpTrack, wave_active_40) == 0x40, "the track's wave is retail +0x40");
_Static_assert(sizeof(InterpTrack) == 0x5C, "tracks are retail 0x5C bytes");
_Static_assert(sizeof(InterpTrackSetup) == 0x5C, "tracks are retail 0x5C bytes");
_Static_assert(__builtin_offsetof(InterpSetTracks, records) == 0x18, "the tracks word is retail +0x18");
_Static_assert(sizeof(InterpTrackStart) == 0x5C, "tracks are retail 0x5C bytes");
_Static_assert(__builtin_offsetof(InterpSetStart, count_14) == 0x14, "the track count is retail +0x14");
_Static_assert(__builtin_offsetof(InterpSetStart, tracks_18) == 0x18, "the tracks word is retail +0x18");
_Static_assert(sizeof(InterpSetStart) == 0x1C, "the set header is retail 0x1C bytes");

extern void arena_free_list0_clone(void* allocation);
extern void *arena_allocate_tracked(u32 size);
extern f32 angle_cosine_16bit(s32 angle);
extern f32 angle_sine_16bit(s32 angle);
extern void *memset(void *destination, int value, u32 size);

void spring_value_disable(void *spring);
void spring_value_disable_copy(void *spring);
void spring_value_set_numbers(float *spring, float number1, float velocity, float number3, float target, float interp_speed, float interp_damping);
void spring_value_set_target(float *spring, float target);
void spring_value_enable(int *spring);
f32 spring_value_step(SpringValue *state);
void interp_set_free(void* allocation);
InterpSetHeader *interp_set_create(s32 count);
float interp_track_value(int *interpolation, int track);
s32 interp_set_step(InterpSet *set);
void interp_track_step(InterpTrack *track, f32 progress);
void interp_track_setup(InterpSetTracks *object, int index, u32 value4, f32 value8, u32 valueC, u32 value10, f32 value14, f32 value18, f32 value1C, f32 value20);
void interp_set_start(InterpSetStart *sequence, s32 frames, f32 scale);

/* --- 0x8022823C: disable a spring value --- */

void *memset(void *dest, int value, unsigned int n);

/* Zeroes (and so disables) a 0x1C-byte SpringValue stepped by spring_value_step. */
void spring_value_disable(void *spring) {
    memset(spring, 0, 0x1C);
}

/* --- 0x80228264: disable a spring value (second copy) --- */

void *memset(void *dest, int value, unsigned int n);

/* Zeroes (and so disables) a 0x1C-byte SpringValue stepped by spring_value_step. */
void spring_value_disable_copy(void *spring) {
    memset(spring, 0, 0x1C);
}

/* --- 0x8022828C: set a spring value's numbers --- */

/*
 * Sets the SpringValue floats: value, velocity, +0x0C, target, duration,
 * damping. The enabled word (+0x00) is left unchanged.
 */
void spring_value_set_numbers(float *spring, float number1, float velocity, float number3, float target, float interp_speed, float interp_damping) {
    spring[1] = number1;
    spring[2] = velocity;
    spring[3] = number3;
    spring[4] = target;
    spring[5] = interp_speed;
    spring[6] = interp_damping;
}

/* --- 0x802282A8: set a spring value's target --- */

/* Sets the SpringValue target (+0x10). */
void spring_value_set_target(float *spring, float target) {
    spring[4] = target;
}

/* --- 0x802282B0: enable a spring value --- */

/* Enables an SpringValue (word 0 = 1). */
void spring_value_enable(int *spring) {
    spring[0] = 1;
}

/* --- 0x802282BC: step a spring value towards its target angle --- */

static const f32 spring_two = 2.0f;

static const f64 spring_pi = 3.14159265;

static const f64 angle_turn = 65536.0;

static const f64 spring_pull = 0.005444444444444445;

f32 spring_value_step(SpringValue *state) {
    f32 denom_base;
    f64 denom_scale;
    f64 value_scale;
    f32 new_velocity;

    if (state->enabled == 0) {
        return state->value;
    }

    new_velocity = state->velocity + (f32)(spring_pull * angle_sine_16bit((s32)(state->target - state->value)));
    denom_base = spring_two;
    denom_scale = spring_pi;
    value_scale = angle_turn;

    state->velocity = new_velocity;
    state->velocity *= state->damping;
    state->value += (f32)(value_scale * (state->velocity / (denom_scale * (denom_base * state->duration))));

    return state->value;
}

/* --- 0x80228374: free an interpolation set --- */

/*
 * Destroys an interpolation set from interp_set_create: clears its active word and
 * frees it.
 */
void interp_set_free(void* allocation) {
    *(unsigned int*)allocation = 0;
    arena_free_list0_clone(allocation);
}

/* --- 0x8022839C: interpolation set constructor --- */

/*
 * Departure from the decomp: the set is
 * one MEM1 block of a hard-coded 0x1C-byte header followed by count 0x5C-byte tracks
 * (count * 0x5C + 0x1C bytes), and the header's tracks word (+0x18) holds the address
 * of the first track (+0x1C). The decomp declares it a pointer, which on the host is
 * 8 bytes at +0x18 and writes its high half over track 0's flags word. The readers
 * (interp_set_step, interp_track_value, interp_track_setup, interp_set_start) take the tracks at retail
 * +0x18 and the 0x5C stride, so the word holds a guest address here (guest.h).
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Allocates the set with arena_allocate_tracked, clears the header and the first count * 0x5C
 * bytes (from the header, as retail does), marks it active, points the tracks word at
 * the block's +0x1C and records the track count.
 */

InterpSetHeader *interp_set_create(s32 count) {
    u32 records_size = count * 0x5C;
    InterpSetHeader *header = arena_allocate_tracked(records_size + 0x1C);

    memset(header, 0, 0x1C);
    memset(header, 0, records_size);
    header->active_00 = 1;
    header->records_18 = GUEST((unsigned char *)header + 0x1C);
    header->count_14 = count;
    return header;
}

/* --- 0x80228418: interpolation track value --- */

/*
 * Departure from the decomp: the set's
 * tracks word (+0x18, read as word 6) is a 32-bit address in retail. The decomp casts
 * the word to a pointer, which on the host is not an address. It holds a guest
 * address (guest.h; the constructor interp_set_create's override stores it), so it is
 * read through HOST().
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Returns the current value (+0x08) of track `track` (0x5C-byte tracks) of the set,
 * with no bounds check.
 */

/*
 * Returns the current value (+0x08) of track track of an interpolation set
 * (tracks pointer at +0x18, 0x5C-byte tracks). No bounds check.
 */
float interp_track_value(int *interpolation, int track) {
    int offset = track * 0x5c;
    char *base = (char *)HOST((GuestPtr)interpolation[6]);

    return *(float *)(base + offset + 8);
}

/* --- 0x8022842C: interpolation set step --- */

/*
 * Departure from the decomp: the set from
 * interp_set_create is one MEM1 block of a 0x1C-byte header and 0x5C-byte tracks, retail
 * sizes hard-coded there. The header's tracks word (+0x18) and each track's output
 * word (+0x0C) are 32-bit addresses in retail; the decomp declares them pointers,
 * which on the host move the tracks word onto track 0, move every track field after
 * +0x0C by 4 (the end value to +0x24) and grow the stride to 0x68, so track 2 would
 * run past the block. interp_track_setup stores the output word as a u32 and interp_set_start
 * and interp_track_value read the tracks at the 0x5C stride. Both words hold guest
 * addresses here (guest.h), read through HOST().
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Advances the set's progress by its step and steps each active track
 * (interp_track_step). Returns -1 when the set is already past its duration, 0 on the step
 * that finishes it (flag 2 set, each active track snapped to its end value and
 * written to its output) and 1 while it runs.
 */

/*
 * Advances an interpolation set by one step. Returns 1 while running, 0 on
 * the step that finishes it (flag 2 set, tracks snapped to their end value)
 * and -1 when it is already past the end.
 */
s32 interp_set_step(InterpSet *set) {
    s32 i;
    InterpTrackHead *track;
    s32 count;
    f32 progress;

    if (set->progress_08 > set->duration_06) {
        return -1;
    }

    set->progress_08 += set->step_0c;
    count = set->count_14;
    progress = set->progress_08 / set->duration_06;

    if (count < 0) {
        return -1;
    }

    track = (InterpTrackHead *)HOST(set->tracks_18);
    for (i = 0; i < count; i++, track++) {
        if (track->flags_00 != 0) {
            interp_track_step(track, progress);
        }
    }

    if (set->progress_08 >= set->duration_06) {
        /* Finished. */
        set->flags_00 |= 2;

        track = (InterpTrackHead *)HOST(set->tracks_18);
        for (i = 0; i < count; i++, track++) {
            if (track->flags_00 != 0) {
                track->value_08 = track->end_1c;
                if (track->out_0c != 0) {
                    *(f32 *)HOST(track->out_0c) = track->value_08;
                }
            }
        }

        return 0;
    }

    return 1;
}

/* --- 0x802285AC: interpolation track step --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the track is
 * one 0x5C-byte record of the set interp_set_create allocates at that hard-coded stride
 * (interp_set_step passes it). Its output word (+0x0C) is a 32-bit address in retail
 * (interp_track_setup stores it as a u32); the decomp declares it a pointer, which on the
 * host moves every later field by 4 (delay, wave, angle) and grows the record to
 * 0x68 bytes, so the step would read and write the next track's fields. The word
 * holds a guest address here (guest.h), written through HOST().
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Advances the track's wave (angle, decay, amplitude, value), then, for a running
 * track, its base and, in mode 2, its two control points, interpolating the new
 * position (quadratic in mode 2, the base in mode 1) and its change; counts the delay
 * down, publishes value and change once the delay is over and writes the value to
 * the output when there is one.
 */

static inline f32 interpolate(f32 start, f32 end, f32 weight) {
    return start + weight * (end - start);
}

void interp_track_step(InterpTrack *track, f32 progress) {
    f32 delta;
    f32 inv_progress;

    inv_progress = (f32)(1.0 - progress);

    if (track->wave_step_48 != 0.0f && track->wave_active_40 != 0) {
        track->wave_angle_58 += track->wave_step_48;

        if (track->wave_angle_58 >= angle_turn) {
            track->wave_angle_58 -= angle_turn;
        }

        if (track->wave_angle_58 <= angle_turn) {
            track->wave_angle_58 += angle_turn;
        }

        if (1.0 != track->wave_decay_4c) {
            track->wave_amp_54 *= track->wave_decay_4c;
            if (track->wave_amp_54 < 0.03) {
                track->wave_active_40 = 0;
            }
        }

        track->wave_value_44 = track->wave_amp_54 * (track->wave_scale_50 * angle_cosine_16bit((s32)track->wave_angle_58));
    }

    if (track->flags_00 & 1) {
        track->base_28 += track->base_step_2c;

        switch (track->mode_04) {
            case 2: {
                f32 base;
                f32 ctrl_a;
                f32 ctrl_b;

                track->ctrl_a_30 += track->ctrl_a_step_34;
                track->ctrl_b_38 += track->ctrl_b_step_3c;
                base = track->base_28;
                ctrl_a = track->ctrl_a_30;
                ctrl_b = track->ctrl_b_38;
                ctrl_a = interpolate(base, ctrl_a, inv_progress);
                ctrl_b = interpolate(base, ctrl_b, progress);
                delta = interpolate(ctrl_a, ctrl_b, progress);
                break;
            }
            case 1:
                delta = track->base_28;
                break;
        }

        {
            f32 old = track->current_24;

            track->current_24 = delta;
            delta -= old;
        }

        if (track->delay_10 != 0) {
            track->delay_10--;
        }
    }

    if (track->delay_10 == 0) {
        track->value_08 = track->current_24 + track->wave_value_44;
        track->delta_14 = delta;
    }

    if (track->flags_00 != 0 && track->out_0c != 0) {
        *(f32 *)HOST(track->out_0c) = track->value_08;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x802287BC: interpolation track setup --- */

/*
 * Departure from the decomp: the set from
 * interp_set_create is one MEM1 block of a hard-coded 0x1C-byte header and 0x5C-byte
 * tracks, and the header's tracks word (+0x18) holds the address of the first track
 * (+0x1C). The decomp declares it a pointer, which on the host reads 8 bytes, the
 * upper half from track 0's flags word. It holds a guest address here (guest.h; the
 * constructor's override stores it), read through HOST(). The track's output word
 * (+0x0C) is already a u32 here.
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Fills track `index`: marks it active and stores its mode, value, output, delay
 * and the four parameters at +0x14..+0x20.
 */

void interp_track_setup(InterpSetTracks *object, int index, u32 value4, f32 value8,
                 u32 valueC, u32 value10, f32 value14, f32 value18,
                 f32 value1C, f32 value20) {
    InterpTrackSetup *record = &((InterpTrackSetup *)HOST(object->records))[index];

    record->active = 1;
    record->value4 = value4;
    record->value8 = value8;
    record->valueC = valueC;
    record->value14 = value14;
    record->value18 = value18;
    record->value1C = value1C;
    record->value20 = value20;
    record->value10 = value10;
}

/* --- 0x802287F4: interpolation set start --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the set from
 * interp_set_create is one MEM1 block of a hard-coded 0x1C-byte header and 0x5C-byte
 * tracks, and the header's tracks word (+0x18) holds the address of the first track
 * (+0x1C). The decomp declares it a pointer, which on the host reads 8 bytes, the
 * upper half from track 0's flags word, and grows the header to 0x20 bytes. It holds
 * a guest address here (guest.h; the constructor's override stores it), read through
 * HOST().
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Starts the set: marks it playing, sets its frame count, time 0 and scale, and for
 * each active track sets the per-frame step toward the target, resets base and value
 * to the start, arms the bounce from a changed current value, and sets the origin,
 * start, speed and the remaining delta.
 */

void interp_set_start(InterpSetStart *sequence, s32 frames, f32 scale)
{
    InterpTrackStart *track;
    InterpWave *bounce;
    s32 count;
    s32 i;
    f32 change;
    f32 zero;

    track = (InterpTrackStart *)HOST(sequence->tracks_18);
    bounce = &track->bounce_40;
    count = sequence->count_14;
    sequence->playing_00 = 1;
    sequence->frames_06 = frames;
    zero = 0.0f;
    sequence->time_08 = zero;
    sequence->scale_0C = scale;
    for (i = 0; i < count; i++) {
        if (track->active_00 != 0) {
            track->step_2C = scale * ((track->target_1C - track->start_08) / (f32)frames);
            track->base_24 = track->start_08;
            track->value_28 = track->start_08;
            change = track->current_18 - track->previous_14;
            if (change != zero) {
                track->previous_14 = track->current_18;
                if (bounce->field_08 != zero) {
                    bounce->field_04 = zero;
                    bounce->field_14 = 1.0f;
                    bounce->field_10 = -change;
                    bounce->field_18 = zero;
                    bounce->flag_00 = 1;
                }
            }
            track->from_34 = track->previous_14;
            track->origin_30 = track->start_08;
            track->speed_3C = track->rate_20;
            track->delta_38 = track->target_1C - track->speed_3C * (f32)frames;
        }
        track++;
    }
}
#pragma STDC FP_CONTRACT OFF
