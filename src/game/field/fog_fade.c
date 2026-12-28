/*
 * fog_fade: fog, light areas and the fade layers.
 */

#include "field_lookup.h"
#include "guest.h"
#include "field_actor.h"
#include "fade_layer_current.h"
#include "fade_layer_tweens.h"
#include "fade_wave_state.h"

typedef signed int s32;

typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;
typedef double f64;
typedef unsigned short u16;
typedef signed short s16;
typedef signed char s8;

typedef struct GXColor {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} GXColor;

typedef struct FadeLayerObjectShownLinked {
    char pad_00[0x34];
    s32 value_34;
} FadeLayerObjectShownLinked;

typedef struct LightAreaMarkTargetsObject {
    char pad_00[0x34];
    s32 target_34;
} LightAreaMarkTargetsObject;

typedef struct LightAreaSwitchRecordList {
    s32 count_00;
    s32 first_04;
} LightAreaSwitchRecordList;

typedef struct LightAreaSwitchRecordTable {
    char pad_00[0x04];
    s32 id_04;
    char pad_08[0x04];
    GuestPtr targets_0C;
    GuestPtr entries_10;
    char pad_14[0x20];
    s32 generation_34;
} LightAreaSwitchRecordTable;

typedef struct LightAreaStepChannel {
    f32 value_00;
    f32 target_04;
    f32 factor_08;
    s32 angle_0C;
    s32 step_10;
    s32 count_14;
} LightAreaStepChannel;

typedef struct LightAreaStepPair {
    u32 word_00;
    u32 word_04;
} LightAreaStepPair;

typedef struct LightAreaStepLayer {
    s8 flag_00;
    s8 mode_01;
    s8 enabled_02;
    s8 kind_03;
    s16 level_04;
    s16 ready_06;
    LightAreaStepPair pair_08;
    u32 word_10;
    u8 pad_14[4];
    f32 float_18;
    f32 float_1C;
    f32 float_20;
    f32 float_24;
    u16 target_28;
    u16 field_2A;
    u8 pad_2C[4];
    u32 field_30;
    u8 pad_34[8];
    s32 count_3C;
} LightAreaStepLayer;

typedef struct LightAreaStepFade {
    s16 state_00[2];
    LightAreaStepChannel channels_04[2];
} LightAreaStepFade;

typedef struct LightAreaStepOutput {
    f32 value_00;
    s32 angle_04;
} LightAreaStepOutput;

typedef struct LightAreaStepOutputs {
    u8 pad_00[0x3C];
    LightAreaStepOutput outputs_3C[2];
} LightAreaStepOutputs;

typedef struct LightAreaStepRecord {
    u8 pad_00[0x34];
    s32 value_34;
    u8 pad_38[0x30];
} LightAreaStepRecord;

typedef struct LightAreaStepBlock {
    s32 count_00;
    GuestPtr records_04;
} LightAreaStepBlock;

typedef struct LightAreaStepTarget {
    u8 pad_00[0x2A];
    u16 id_2A;
} LightAreaStepTarget;

typedef struct FadeLayerResetLayer {
    s8 flag_00;
    s8 mode_01;
    s8 enabled_02;
    s8 kind_03;
    s16 level_04;
    s16 ready_06;
    LightAreaStepPair pair_08;
    u32 word_10;
    u8 pad_14[4];
    f32 float_18;
    f32 float_1C;
    f32 float_20;
    f32 float_24;
    u16 target_28;
    u16 field_2A;
    u32 field_2C;
    u32 field_30;
    u32 field_34;
    u32 field_38;
    s32 count_3C;
} FadeLayerResetLayer;

_Static_assert(sizeof(LightAreaStepLayer) == 0x40, "fade layers keep their retail 0x40 bytes");
_Static_assert(sizeof(LightAreaStepRecord) == 0x68, "field records are 0x68 bytes");

extern char light_area_mark_targets_message[];
extern LightAreaStepFade fade_waves;
extern FadeLayerTweens fade_layer_tweens;
extern char fade_layer_request[];
extern FadeLayerCurrent fade_layer_current;
extern u8 live_camera[];
extern f32 fog_near;
extern f32 fog_far;
extern int float_nan[];
extern int fdlibm_huge_value[];
extern FieldActor *player_actor;
extern s32 field_data_registry_count;
extern s32 field_fog_enabled;
extern u32 fog_off_color;

extern double __frsqrte(double value);
extern s32 angle_difference_wrapped(s32 angle, s32 offset);
extern s32 stage_is_open_sky(void);
extern LightAreaMarkTargetsObject *field_record_find_key(LightAreaMarkTargetsObject *object, u16 index);
extern LightAreaMarkTargetsObject *field_record_find_id(LightAreaMarkTargetsObject *object, u16 index);
extern LightAreaSwitchRecordTable *field_record_find_from_file(u16 id, u32 *container);
extern LightAreaSwitchRecordTable *field_record_find_from_file_twin(u16 id, u32 *container);
extern void boot_store_three_words(u32 first, u32 second, u32 third);
extern void debug_print_compiled_out(const char *format, ...);
extern void fn_802517A8(s32 mode, f32 a, f32 b, f32 c, f32 d, GXColor color);
extern s32 game_rand(void);
extern void render_forget_loaded_state(void);
/* Port: --dreamcast-fog (src/features/restorations/dreamcast_fog.c). */
extern int skies_dreamcast_fog_ramp(float start, float end, float height, float width, float near_z, float far_z,
                                    float *fog_start, float *fog_end);

void fog_turn_off(void);
void fog_set_linear(u32 packed_color, f32 scale);
void fog_turn_off_twin(void);
void fade_layer_apply_fog(void);
void fade_wave_primary_start_bounded(s32 value, s32 count, float start, float end);
void fade_wave_secondary_start(s32 value, s32 count, float start, float end);
void fade_wave_primary_start(s32 value, s32 count, float start, float end);
void fade_layer_range_tween_start(s32 mode, void *unused, float first, float second, float third, float fourth);
void fade_layer_range_set(f32 value1, f32 value2);
void fade_layer_tween_start(s32 steps, f32 value0, f32 value1);
void fade_layer_colour_tween_start(u32 color, s32 steps);
void fade_layer_tween_step(void);
int fade_layer_object_shown(FieldActor *object);
void light_area_mark_targets(s32 target, LightAreaMarkTargetsObject *self, s32 *list);
void light_area_mark_file(void *table);
s32 light_area_release_file(void *owner);
void fade_layer_set_target_id(int value_wide);
void fade_layer_set_floats(float first, float second);
void fade_layer_set_colour(void *color);
void fade_layer_set_enabled(int enabled);
void fade_layer_set_level(int level_wide);
void fade_layer_set_mode(int mode);
void fade_layer_set_active(int active);
void light_area_switch_record(void);
void light_area_step(void);
void fade_layer_reset(void);

/* --- 0x800D2048: turn the fog off --- */

/*
 * Departure from the decomp: retail passes the fog colour
 * to GXSetFog (fn_802517A8) as a pointer to a stack copy of the colour word
 * fog_off_color (the PowerPC EABI's struct-by-value), so GX reads its bytes in memory
 * order (r, g, b, a: the word's bytes from the most significant); the host's bridge
 * (src/sdk/bridge_generated.c) takes GXColor by value, where the decomp passed the
 * pointer, so the colour came from the pointer's low bits. The colour is built from
 * the word and passed by value. fog_turn_off_twin is the same function.
 * Port rule: preserve retail ABI and data assumptions (endianness); "Packed
 * color conversion and equality contracts".
 */

/* GXSetFog(GX_FOG_NONE) with every parameter lbl_803493C8 and the colour fog_off_color,
   then render_forget_loaded_state. */
void fog_turn_off(void) {
    u32 word = fog_off_color;
    f32 value = 0.0f;
    GXColor color;

    color.r = (u8)(word >> 24);
    color.g = (u8)(word >> 16);
    color.b = (u8)(word >> 8);
    color.a = (u8)word;
    fn_802517A8(0, value, value, value, value, color);
    render_forget_loaded_state();
}

/* --- 0x800D208C: set a linear fog in a packed colour --- */

/*
 * Departure from the decomp: retail passes the fog colour to GXSetFog (fn_802517A8) as a pointer to a stack copy
 * (the PowerPC EABI's struct-by-value); the host's bridge
 * (src/sdk/bridge_generated.c) takes GXColor by value, where the decomp passed the
 * pointer, so the fog took its colour from the pointer's low bits. The colour is
 * passed by value.
 * Port rule: preserve retail ABI and data assumptions; "Packed color conversion
 * and equality contracts".
 */

/*
 * fog_set_linear: sets a linear fog in a packed colour.
 *
 * Game: a linear fog in one colour (which scenes use it is not recorded).
 * In: the packed colour (red, green, blue at shifts 8, 16 and 24); a scale; the shared
 *   planes fog_near and fog_far.
 * Out: nothing.
 * Side effects: GXSetFog(GX_FOG_LIN) from lbl_803493CC * scale to the negated planes, in the
 *   opaque colour; then render_forget_loaded_state.
 * Confirmed: read from code; the fog took its colour from a pointer's low bits until it passed
 *   the colour by value (the development notes, "GXColor goes to the SDK by pointer").
 */
void fog_set_linear(u32 packed_color, f32 scale) {
    GXColor color;

    color.r = (u8)(packed_color >> 8);
    color.g = (u8)(packed_color >> 16);
    color.b = (u8)(packed_color >> 24);
    color.a = 0xFF;
    fn_802517A8(2, -20000.0f * scale, -fog_far, -fog_near, -fog_far, color);
    render_forget_loaded_state();
}

/* --- 0x800D20FC: turn the fog off --- */

/*
 * Departure from the decomp: retail passes the fog colour
 * to GXSetFog (fn_802517A8) as a pointer to a stack copy of the colour word
 * fog_off_color (the PowerPC EABI's struct-by-value), so GX reads its bytes in memory
 * order (r, g, b, a: the word's bytes from the most significant); the host's bridge
 * (src/sdk/bridge_generated.c) takes GXColor by value, where the decomp passed the
 * pointer, so the colour came from the pointer's low bits. The colour is built from
 * the word and passed by value. fog_turn_off is the same function.
 * Port rule: preserve retail ABI and data assumptions (endianness); "Packed
 * color conversion and equality contracts".
 */

/* GXSetFog(GX_FOG_NONE) with every parameter lbl_803493C8 and the colour fog_off_color,
   then render_forget_loaded_state. */
void fog_turn_off_twin(void) {
    u32 word = fog_off_color;
    f32 value = 0.0f;
    GXColor color;

    color.r = (u8)(word >> 24);
    color.g = (u8)(word >> 16);
    color.b = (u8)(word >> 8);
    color.a = (u8)word;
    fn_802517A8(0, value, value, value, value, color);
    render_forget_loaded_state();
}

/* --- 0x800D2140: set the fog from the fade layer --- */

#define NAN_VALUE (*(float *)float_nan)

#define HUGE_VALUE (*(float *)fdlibm_huge_value)

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */

static inline double fade_layer_apply_fog_sqrt(double value)
{
    if (value > 0.0) {
        double estimate = __frsqrte(value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        estimate = .5 * estimate * (3.0 - estimate * estimate * value);
        return value * estimate;
    } else if (value == 0) {
        return 0;
    } else if (value) {
        return NAN_VALUE;
    }

    return HUGE_VALUE;
}

/*
 * fade_layer_apply_fog: set the fog from the fade layer.
 *
 * Game: from the previous layer record (fade_layer_current): with a range, fog type 4 on ordinary stages
 *   and type 5 on the open sky maps, in the layer's colour; without one, fog off. Then forgets
 *   the loaded render state. The layer's start and end are the fog's amount at its height
 *   and width planes (script_cmd_fade_mode_on): a range is an end above the start, a fog
 *   that thickens with depth. The Dreamcast also draws one that thins (its fog table,
 *   US 1ST_READ.BIN 0x8C0CC634) and one of the same amount at every depth, which this turns
 *   off: the opening's night flight over the clouds asks for 1 at the camera and 0 at 2000
 *   (me201a, the same on both discs), burning Nasr 0.8 everywhere (me013f).
 * In: none.
 * Out: none.
 * Side effects: sets the fog (fn_802517A8).
 * Confirmed: the layer's values traced in a run of the opening (tools/routes/opening-antonio.txt:
 *   start 0.2 end 0.5 from frame 4177, start 1 end 0 from 4511, so fog off; 2026-12-20) and
 *   of eleven other scenes (docs/restorations.md, 2026-12-20); the rest read from the code and
 *   the decompiled source.
 *
 * Port: with --dreamcast-fog, a layer without a range that the Dreamcast fogs is drawn as it
 * fogs it, with a linear fog from its planes, wherever that line matches the Dreamcast's
 * within a hundredth (skies_dreamcast_fog_ramp): the opening's night flight, and scenes held
 * at one amount such as burning Nasr (me013f) and Alfonso's escape (me101c). Off by default,
 * as Legends does (docs/restorations.md).
 */
void fade_layer_apply_fog(void)
{
    GXColor color;
    f32 start;
    f32 end;
    f32 span;
    f32 height;
    f32 width;
    f32 limit;
    f32 depth;
    f32 offset;
    f32 negative_height;
    f32 steps;
    f32 scaled;
    f32 remaining;
    f32 first;
    s32 count;
    u32 packed;

    width = fade_layer_current.width;
    height = fade_layer_current.height;
    if (width > -1.0f) {
        width = -256.0f;
    }
    limit = width * 0.00390625f;
    if (height > limit) {
        height = limit;
    }
    start = fade_layer_current.start;
    end = fade_layer_current.end;
    packed = fade_layer_current.color;
    span = end - start;
    color.a = 0xFF;
    color.r = packed >> 16;
    color.g = packed >> 8;
    color.b = packed;
    if (span > 0.0f) {
        if (stage_is_open_sky() == 0) {
            negative_height = -height;
            depth = (f32)(96.0 * fade_layer_apply_fog_sqrt(-width) / (end * end + 0.01f));
            offset = depth - negative_height;
            scaled = start * offset;
            remaining = 1.0f - end;
            fn_802517A8(4, negative_height - scaled * 0.5f, remaining * offset + depth, -fog_near,
                        -fog_far, color);
        } else {
            count = (s32)((width - height) / span);
            if (count < 0) {
                count = -count;
            }
            steps = (f32)count;
            first = -(steps * start + height);
            fn_802517A8(5, first, steps * end + first, -fog_near, -fog_far, color);
        }
    } else if (skies_dreamcast_fog_ramp(start, end, fade_layer_current.height, fade_layer_current.width, -fog_near,
                                        -fog_far, &first, &steps)) {
        fn_802517A8(2 /* GX_FOG_PERSP_LIN */, first, steps, -fog_near, -fog_far, color);
    } else {
        fn_802517A8(0, 0.0f, 0.0f, 0.0f, 0.0f, color);
    }
    render_forget_loaded_state();
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x800D23A8: start the primary wave unless its end is at the limit --- */

/*
 * fade_wave_primary_start_bounded: start the primary wave unless its end is at the limit.
 *
 * Game: with an end below lbl_80349408 and more than one step, sets the primary channel of
 *   fade_waves to mode 2 with the start, end, value and an angle step of 0x10000 / count;
 *   otherwise turns it off.
 * In: value, count, start, end.
 * Out: none.
 * Side effects: writes fade_waves.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the
 *   block feeds two values of the camera snapshot (live_camera +0x3C), so this is probably a
 *   screen shake, not seen in a run
 */
void fade_wave_primary_start_bounded(s32 value, s32 count, float start, float end) {
    if (1.0f > end && count > 1) {
        (*(FadeWaveState *)&fade_waves).mode = 2;
        (*(FadeWaveState *)&fade_waves).start = start;
        (*(FadeWaveState *)&fade_waves).end_0C = end;
        (*(FadeWaveState *)&fade_waves).value_10 = value;
        (*(FadeWaveState *)&fade_waves).step = 0x10000 / count;
    } else {
        (*(FadeWaveState *)&fade_waves).mode = 0;
    }
}

/* --- 0x800D23F8: start the secondary wave --- */

/*
 * fade_wave_secondary_start: start the secondary wave.
 *
 * Game: sets the secondary channel of fade_waves to mode 1 with the start, end, value (at least
 *   1) and an angle step of 0x10000 / count; a count below 2 zeroes the end.
 * In: value, count, start, end.
 * Out: none.
 * Side effects: writes fade_waves.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the
 *   block feeds two values of the camera snapshot (live_camera +0x3C), so this is probably a
 *   screen shake, not seen in a run
 */
void fade_wave_secondary_start(s32 value, s32 count, float start, float end) {
    (*(FadeWaveState *)&fade_waves).mode_02 = 1;
    (*(FadeWaveState *)&fade_waves).start_1C = start;
    (*(FadeWaveState *)&fade_waves).end_20 = end;
    (*(FadeWaveState *)&fade_waves).value_30 = value > 1 ? value : 1;

    if (count < 2) {
        (*(FadeWaveState *)&fade_waves).end_20 = 0.0f;
    } else {
        (*(FadeWaveState *)&fade_waves).step_2C = 0x10000 / count;
    }
}

/* --- 0x800D244C: start the primary wave --- */

/*
 * fade_wave_primary_start: start the primary wave.
 *
 * Game: sets the primary channel of fade_waves to mode 1 with the start, end, value (at least 1)
 *   and an angle step of 0x10000 / count; a count below 2 zeroes the end.
 * In: value, count, start, end.
 * Out: none.
 * Side effects: writes fade_waves.
 * Confirmed: read from the code and the decompiled source; not traced in a run; the
 *   block feeds two values of the camera snapshot (live_camera +0x3C), so this is probably a
 *   screen shake, not seen in a run
 */
void fade_wave_primary_start(s32 value, s32 count, float start, float end) {
    (*(FadeWaveState *)&fade_waves).mode = 1;
    (*(FadeWaveState *)&fade_waves).start = start;
    (*(FadeWaveState *)&fade_waves).end = end;
    (*(FadeWaveState *)&fade_waves).value_18 = value > 1 ? value : 1;

    if (count < 2) {
        (*(FadeWaveState *)&fade_waves).end = 0.0f;
    } else {
        (*(FadeWaveState *)&fade_waves).step = 0x10000 / count;
    }
}

/* --- 0x800D249C: start tweening the fade layer's range --- */

/*
 * fade_layer_range_tween_start: start tweening the fade layer's range.
 *
 * Game: clamps four floats to 0..1 and stores them as the current and target values of the layer's
 *   start and end, over the given number of steps.
 * In: steps, unused, new start, current start, new end, current end.
 * Out: none.
 * Side effects: writes fade_layer_tweens.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void fade_layer_range_tween_start(s32 mode, void *unused, float first, float second,
                 float third, float fourth) {
    float bound;

    if (mode < 1) {
        return;
    }

    bound = 1.0f;
    if (bound < first) {
        first = bound;
    } else {
        bound = 0.0f;
        if (bound > first) {
            first = bound;
        }
    }

    bound = 1.0f;
    if (bound < second) {
        second = bound;
    } else {
        bound = 0.0f;
        if (bound > second) {
            second = bound;
        }
    }

    bound = 1.0f;
    if (bound < third) {
        third = bound;
    } else {
        bound = 0.0f;
        if (bound > third) {
            third = bound;
        }
    }

    bound = 1.0f;
    if (bound < fourth) {
        fourth = bound;
    } else {
        bound = 0.0f;
        if (bound > fourth) {
            fourth = bound;
        }
    }

    fade_layer_tweens.second = second;
    fade_layer_tweens.fourth = fourth;
    fade_layer_tweens.first = first;
    fade_layer_tweens.third = third;
    fade_layer_tweens.mode = mode;
}

/* --- 0x800D2554: set the fade layer's range in one step --- */

/*
 * fade_layer_range_set: set the fade layer's range in one step.
 *
 * Game: fade_layer_range_tween_start from the layer's current start and end to the two values, one
 *   step.
 * In: start, end.
 * Out: none.
 * Side effects: writes fade_layer_tweens.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void fade_layer_range_set(f32 value1, f32 value2) {
    fade_layer_range_tween_start(1, &(*(FadeLayerCurrent *)&fade_layer_current), value1, (*(FadeLayerCurrent *)&fade_layer_current).start,
                value2, (*(FadeLayerCurrent *)&fade_layer_current).end);
}

/* --- 0x800D258C: starts the fade layer tween of float_18/float_20 --- */

/* Starts the fade layer tween of float_18/float_20: starts from the
 * previous layer (fade_layer_current), targets value0/value1, over `steps`
 * frames (stepped by fade_layer_tween_step). */
void fade_layer_tween_start(s32 steps, f32 value0, f32 value1) {
    f32 start0 = ((f32 *)&fade_layer_current)[6];
    f32 start1 = ((f32 *)&fade_layer_current)[8];

    if (steps >= 1) {
        ((f32 *)&fade_layer_tweens)[10] = start0;
        ((f32 *)&fade_layer_tweens)[14] = start1;
        ((f32 *)&fade_layer_tweens)[11] = value0;
        ((f32 *)&fade_layer_tweens)[15] = value1;
        /* tween block +0x48: step count */
        *(s32 *)&((f32 *)&fade_layer_tweens)[18] = steps;
    }
}

/* --- 0x800D25C4: start tweening the fade layer's colour --- */

/* Starts the fade layer colour tween from the previous layer's packed
 * colour (fade_layer_current + 0x10) to `color` over `steps` frames. The block
 * keeps channels at +0x08/+0x0C/+0x10 (bits 16/8/0), targets 0x18..0x20. */
/*
 * fade_layer_colour_tween_start: start tweening the fade layer's colour.
 *
 * Game: from the previous layer's colour to the given one over a number of frames.
 * In: colour, steps.
 * Out: none.
 * Side effects: writes fade_layer_tweens.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void fade_layer_colour_tween_start(u32 color, s32 steps) {
    u32 current;
    u32 current0;
    u32 current1;
    u32 current2;
    u32 color0;
    u32 color1;
    u32 color2;

    current = *(u32 *)(((u8 *)&fade_layer_current) + 0x10);
    if (steps >= 1) {
        current0 = current & 0xFF;
        current1 = (current >> 0x08) & 0xFF;
        current2 = (current >> 0x10) & 0xFF;
        color0 = color & 0xFF;
        color1 = (color >> 0x08) & 0xFF;
        color2 = (color >> 0x10) & 0xFF;
        *(f32 *)(((u8 *)&fade_layer_tweens) + 0x10) = (f32)current0;
        *(f32 *)(((u8 *)&fade_layer_tweens) + 0x0C) = (f32)current1;
        *(f32 *)(((u8 *)&fade_layer_tweens) + 0x08) = (f32)current2;
        *(f32 *)(((u8 *)&fade_layer_tweens) + 0x20) = (f32)color0;
        *(f32 *)(((u8 *)&fade_layer_tweens) + 0x1C) = (f32)color1;
        *(f32 *)(((u8 *)&fade_layer_tweens) + 0x18) = (f32)color2;
        /* colour step count */
        *(s32 *)(((u8 *)&fade_layer_tweens) + 0x24) = steps;
    }
}

/* --- 0x800D2688: step the fade layer's tweens --- */

/*
 * fade_layer_tween_step: step the fade layer's tweens.
 *
 * Game: moves the colour channels and the four range floats one step toward their targets, landing
 *   exactly on the last, and writes them to the current layer record (fade_layer_request).
 * In: none.
 * Out: none.
 * Side effects: writes fade_layer_tweens and fade_layer_request.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void fade_layer_tween_step(void) {
    s32 steps;

    steps = *(s32 *)(((char *)&fade_layer_tweens) + 0x24);
    if (steps > 0) {
        f32 target;
        f32 current;
        f32 step_count;
        step_count = (f32)steps;
        current = *(f32 *)(((char *)&fade_layer_tweens) + 0x08);
        target = *(f32 *)(((char *)&fade_layer_tweens) + 0x18);
        if (current != target) {
            if (steps == 1) {
                *(f32 *)(((char *)&fade_layer_tweens) + 0x08) = target;
            } else {
                *(f32 *)(((char *)&fade_layer_tweens) + 0x08) = current + ((target - current) / step_count);
            }
        }
        current = *(f32 *)(((char *)&fade_layer_tweens) + 0x0C);
        target = *(f32 *)(((char *)&fade_layer_tweens) + 0x1C);
        if (current != target) {
            if (steps == 1) {
                *(f32 *)(((char *)&fade_layer_tweens) + 0x0C) = target;
            } else {
                *(f32 *)(((char *)&fade_layer_tweens) + 0x0C) = current + ((target - current) / step_count);
            }
        }
        current = *(f32 *)(((char *)&fade_layer_tweens) + 0x10);
        target = *(f32 *)(((char *)&fade_layer_tweens) + 0x20);
        if (current != target) {
            if (steps == 1) {
                *(f32 *)(((char *)&fade_layer_tweens) + 0x10) = target;
            } else {
                *(f32 *)(((char *)&fade_layer_tweens) + 0x10) = current + ((target - current) / step_count);
            }
        }
        *(u32 *)(((char *)&fade_layer_tweens) + 0x00) = (unsigned char)(s32)*(f32 *)(((char *)&fade_layer_tweens) + 0x08);
        *(u32 *)(((char *)&fade_layer_tweens) + 0x00) <<= 8;
        *(u32 *)(((char *)&fade_layer_tweens) + 0x00) |= (unsigned char)(s32)*(f32 *)(((char *)&fade_layer_tweens) + 0x0C);
        *(u32 *)(((char *)&fade_layer_tweens) + 0x00) <<= 8;
        *(u32 *)(((char *)&fade_layer_tweens) + 0x00) |= (unsigned char)(s32)*(f32 *)(((char *)&fade_layer_tweens) + 0x10);
        *(u32 *)(((char *)&fade_layer_tweens) + 0x00) |= 0xFF000000;
        *(u32 *)(fade_layer_request + 0x10) = *(u32 *)(((char *)&fade_layer_tweens) + 0x00);
        --*(s32 *)(((char *)&fade_layer_tweens) + 0x24);
    }
    steps = *(s32 *)(((char *)&fade_layer_tweens) + 0x48);
    if (steps > 0) {
        f32 target;
        f32 current;
        f32 step_count;
        step_count = (f32)steps;
        current = *(f32 *)(((char *)&fade_layer_tweens) + 0x28);
        target = *(f32 *)(((char *)&fade_layer_tweens) + 0x2C);
        if (current != target) {
            if (steps == 1) {
                *(f32 *)(((char *)&fade_layer_tweens) + 0x28) = target;
            } else {
                *(f32 *)(((char *)&fade_layer_tweens) + 0x28) = current + ((target - current) / step_count);
            }
        }
        current = *(f32 *)(((char *)&fade_layer_tweens) + 0x30);
        target = *(f32 *)(((char *)&fade_layer_tweens) + 0x34);
        if (current != target) {
            if (steps == 1) {
                *(f32 *)(((char *)&fade_layer_tweens) + 0x30) = target;
            } else {
                *(f32 *)(((char *)&fade_layer_tweens) + 0x30) = current + ((target - current) / step_count);
            }
        }
        current = *(f32 *)(((char *)&fade_layer_tweens) + 0x38);
        target = *(f32 *)(((char *)&fade_layer_tweens) + 0x3C);
        if (current != target) {
            if (steps == 1) {
                *(f32 *)(((char *)&fade_layer_tweens) + 0x38) = target;
            } else {
                *(f32 *)(((char *)&fade_layer_tweens) + 0x38) = current + ((target - current) / step_count);
            }
        }
        current = *(f32 *)(((char *)&fade_layer_tweens) + 0x40);
        target = *(f32 *)(((char *)&fade_layer_tweens) + 0x44);
        if (current != target) {
            if (steps == 1) {
                *(f32 *)(((char *)&fade_layer_tweens) + 0x40) = target;
            } else {
                *(f32 *)(((char *)&fade_layer_tweens) + 0x40) = current + ((target - current) / step_count);
            }
        }
        *(f32 *)(fade_layer_request + 0x18) = *(f32 *)(((char *)&fade_layer_tweens) + 0x28);
        *(f32 *)(fade_layer_request + 0x20) = *(f32 *)(((char *)&fade_layer_tweens) + 0x38);
        *(f32 *)(fade_layer_request + 0x1C) = *(f32 *)(((char *)&fade_layer_tweens) + 0x30);
        *(f32 *)(fade_layer_request + 0x24) = *(f32 *)(((char *)&fade_layer_tweens) + 0x40);
        *(s32 *)(((char *)&fade_layer_tweens) + 0x48) = *(s32 *)(((char *)&fade_layer_tweens) + 0x48) - 1;
    }
}

/* --- 0x800D2924: whether an object shows under the fade layer --- */

/*
 * fade_layer_object_shown: whether an object shows under the fade layer.
 *
 * Game: with the layer idle every object shows; with its group 0xFFFF none; otherwise only objects
 *   whose record (+0x1C8) carries the layer's group number at +0x34. Stores the answer inverted
 *   at object +0x184.
 * In: the object.
 * Out: 1 or 0.
 * Side effects: writes the object. The port's addition: an object a mod's script shows from every
 *   floor (record_show_everywhere) shows whatever the layer says; no disc script does that.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
/* skies: the mark at a record's +0x34 of an object shown from every floor. The layer's generations
 * count up from 0 and never reach it. */
#define RECORD_SHOWN_EVERYWHERE ((s32)0x80000000)

/* skies: writes a generation at a record's +0x34, unless the object is shown from every floor. */
static inline void record_mark(s32 *mark, s32 generation)
{
    if (*mark != RECORD_SHOWN_EVERYWHERE) {
        *mark = generation;
    }
}

/* skies: shows an object from every floor for as long as its file is loaded (object_shown(key, 2)). */
void record_show_everywhere(FieldActor *object)
{
    if (object->input != 0) {
        ((FadeLayerObjectShownLinked *)skies_host_address(object->input))->value_34 = RECORD_SHOWN_EVERYWHERE;
    }
}

int fade_layer_object_shown(FieldActor *object)
{
    int result;

    if ((*(FadeLayerCurrent *)&fade_layer_current).ready == 0 ||
        (object->input != 0 && /* skies: shown from every floor */
         ((FadeLayerObjectShownLinked *)skies_host_address(object->input))->value_34 == RECORD_SHOWN_EVERYWHERE)) {
        object->mode_184 = 0;
        result = 1;
    } else if ((*(FadeLayerCurrent *)&fade_layer_current).secondary_id == 0xFFFF) {
        object->mode_184 = 1;
        result = 0;
    } else if (object->input != 0) {
        if ((*(FadeLayerCurrent *)&fade_layer_current).generation_3C == ((FadeLayerObjectShownLinked *)skies_host_address(object->input))->value_34) {
            object->mode_184 = 0;
            result = 1;
        } else {
            object->mode_184 = 1;
            result = 0;
        }
    } else {
        object->mode_184 = 0;
        result = 1;
    }

    return result;
}

/* --- 0x800D29B4: mark a light area's target records with the current generation --- */

/*
 * Departure from the decomp: the value it stores is the s32 generation light_area_switch_record
 * passes, so the parameter and the record field +0x34 are s32 instead of pointers
 * (an 8-byte store would overwrite the record's object slot at +0x38); the registry
 * node has its host layout (field_lookup.h). field_record_find_id and field_record_find_key take and
 * return host pointers.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h).
 *
 * For each id in the count-prefixed list: a non-negative id is the index of a record
 * in `self` (field_record_find_id; logged with light_area_mark_targets_message when missing); a negative id is
 * a record key, searched in the file that matched the previous negative id, then in
 * every other registered file. Each found record gets `target` at +0x34.
 */

void light_area_mark_targets(s32 target, LightAreaMarkTargetsObject *self, s32 *list)
{
    LookupNode *node;
    s32 count;
    s32 index;
    LightAreaMarkTargetsObject *candidate;
    s32 *cursor;
    LightAreaMarkTargetsObject *found = 0;
    LightAreaMarkTargetsObject *object;

    if (list == 0) {
        return;
    }
    if ((count = *list) > 0) {
        cursor = list + 1;
        do {
            index = *cursor;
            if (index >= 0) {
                object = field_record_find_id(self, (u16)index);
                if (object != 0) {
                    record_mark(&object->target_34, target);
                } else {
                    debug_print_compiled_out(light_area_mark_targets_message, index);
                }
            } else {
                if (found != 0) {
                    object = field_record_find_key(found, (u16)index);
                } else {
                    object = 0;
                }
                if (object == 0) {
                    if (field_data_registry_count > 0) {
                        if (found == 0) {
                            node = field_data_registry;
                            while (node != 0 && object == 0) {
                                candidate = node->block_04;
                                if (candidate != 0 && self != candidate) {
                                    object = field_record_find_key(candidate, (u16)index);
                                }
                                node = node->next_30;
                            }
                        } else {
                            node = field_data_registry;
                            while (node != 0 && object == 0) {
                                candidate = node->block_04;
                                if (candidate != 0 && self != candidate && found != candidate) {
                                    object = field_record_find_key(candidate, (u16)index);
                                }
                                node = node->next_30;
                            }
                        }
                        if (object != 0) {
                            record_mark(&object->target_34, target);
                            found = candidate;
                        }
                    }
                } else {
                    record_mark(&object->target_34, target);
                }
            }
            cursor++;
        } while (--count > 0);
    }
}

/* --- 0x800D2B1C: mark a newly published field data file's records for the light area --- */

/*
 * Departure from the decomp: the file keeps its retail layout, so its records word
 * and a record's +0x0C target list are guest addresses (guest.h, model_data.h); the
 * light state fade_layer_current keeps its retail layout (config/data_layouts.json), so
 * its current record +0x30 is a guest address too.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Stamps every record's +0x34 with the light state's generation minus one. Then,
 * when the state has a current record with a non-empty target list, every negative
 * (key) target found in this file (field_record_find_key) gets the current generation.
 */

void light_area_mark_file(void *table)
{
    u8 *table_bytes = table;
    s32 generation = (*(FadeLayerCurrent *)&fade_layer_current).generation_3C - 1;
    s32 count;

    if ((count = *(s32 *)table_bytes) > 0) {
        u8 *entry = HOST(*(GuestPtr *)(table_bytes + 4));

        do {
            *(s32 *)(entry + 0x34) = generation;
            entry += 0x68;
        } while (--count > 0);
    }

    {
        u8 *container = HOST((*(FadeLayerCurrent *)&fade_layer_current).container_30);

        if (container != 0) {
            u8 *keys = HOST(*(GuestPtr *)(container + 0x0C));
            s32 *key;
            s32 key_count;
            s32 current_generation = (*(FadeLayerCurrent *)&fade_layer_current).generation_3C;

            if (keys != 0 && (key_count = *(s32 *)keys) > 0) {
                key = (s32 *)(keys + 4);

                do {
                    if (*key < 0) {
                        u8 *found =
                            field_record_find_key(table, *key);
                        if (found != 0) {
                            *(s32 *)(found + 0x34) = current_generation;
                        }
                    }
                    key++;
                    key_count--;
                } while (key_count > 0);
            }
        }
    }
}

/* --- 0x800D2BF0: release the light area's hold on a field data file --- */

/*
 * Departure from the decomp: the light state fade_layer_current keeps its retail layout
 * (config/data_layouts.json), so the two files it holds (+0x34, +0x38) are guest
 * addresses (guest.h) next to their records (+0x2C, +0x30).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Clears the current file (+0x38) and record (+0x30) when that file is `owner`, and
 * likewise the primary file (+0x34) and record (+0x2C); returns whether either was
 * cleared.
 */

s32 light_area_release_file(void *owner) {
    s32 released = 0;

    if (HOST((*(FadeLayerCurrent *)&fade_layer_current).primary_owner_38) == owner) {
        (*(FadeLayerCurrent *)&fade_layer_current).primary_owner_38 = 0;
        (*(FadeLayerCurrent *)&fade_layer_current).container_30 = 0;
        released = 1;
    }

    if (HOST((*(FadeLayerCurrent *)&fade_layer_current).secondary_owner_34) == owner) {
        (*(FadeLayerCurrent *)&fade_layer_current).secondary_owner_34 = 0;
        (*(FadeLayerCurrent *)&fade_layer_current).primary_2C = 0;
        released = 1;
    }

    return released;
}

/* --- 0x800D2C44: set the fade layer's target id --- */

/* Sets the current fade layer's target id (+0x28) unless it is 0xFFFF
 * (the script "unset" sentinel 0x7FFFFFFF truncates to 0xFFFF). */
/*
 * fade_layer_set_target_id: set the fade layer's target id.
 *
 * Game: stores the id at the current layer record +0x28 unless it is 0xFFFF.
 * In: the id.
 * Out: none.
 * Side effects: writes fade_layer_request.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void fade_layer_set_target_id(int value_wide) { u16 value = (u16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    if (value != 0xffff) {
        *(u16 *)(fade_layer_request + 0x28) = value;
    }
}

/* --- 0x800D2C60: sets the current fade layer's float_18 and float_20 --- */

/* Sets the current fade layer's float_18 and float_20. */
void fade_layer_set_floats(float first, float second) {
    *(float *)(fade_layer_request + 0x18) = first;
    *(float *)(fade_layer_request + 0x20) = second;
}

/* --- 0x800D2C74: sets the current fade layer's packed ARGB colour (+0x10) --- */

/* Sets the current fade layer's packed ARGB colour (+0x10); the
 * argument is a colour word despite the pointer type. */
void fade_layer_set_colour(void *color) {
    *(void **)(fade_layer_request + 0x10) = color;
}

/* --- 0x800D2C84: sets the current fade layer's enabled byte (+0x02) --- */

/* Sets the current fade layer's enabled byte (+0x02). */
void fade_layer_set_enabled(int enabled) {
    ((unsigned char *)&fade_layer_request)[2] = enabled;
}

/* --- 0x800D2C94: sets the current fade layer's s16 level (+0x04) --- */

/* Sets the current fade layer's s16 level (+0x04). */
void fade_layer_set_level(int level_wide) { signed char level = (signed char)level_wide; /* skies: narrowed on entry, as on PowerPC */
    *(short *)(fade_layer_request + 4) = level;
}

/* --- 0x800D2CA8: sets the current fade layer's mode byte (+0x01) --- */

extern void skies_load_where_saved_fade_set(void);

/*
 * fade_layer_set_mode: set the fade layer's mode.
 *
 * Game: writes the mode byte (+0x01) of the fade layer asked for (fade_layer_request); 1 after a
 *   tween start. It is the last step of script_cmd_fade_mode_on, the command scene scripts
 *   colour a field with (the red alert in Alfonso's ship, set by the save room's load branch
 *   BBBBBBBBBB in me101b; the pale blue outside, set by M04104 at the door).
 * In: the mode.
 * Out: none.
 * Side effects: writes fade_layer_request +0x01. With --load-where-saved (decision 0033), while a
 *   loaded scene sets up, the saved colour is put back (src/features/saves/load_where_saved.c).
 * Confirmed: traced in a run (route 101b, layer dumps of the walk and the load), 2026-11-20
 */
void fade_layer_set_mode(int mode) {
    ((unsigned char *)&fade_layer_request)[1] = mode;
    skies_load_where_saved_fade_set(); /* skies: --load-where-saved (decision 0033) */
}

/* --- 0x800D2CB8: sets the current fade layer's active flag (+0x00) --- */

/* Sets the current fade layer's active flag (+0x00). */
void fade_layer_set_active(int active) {
    ((unsigned char *)&fade_layer_request)[0] = active;
}

/* --- 0x800D2CC4: switch the light area to the record the light input names --- */

/*
 * Departure from the decomp: the light state fade_layer_current keeps its retail layout
 * (config/data_layouts.json), so its records (+0x2C, +0x30) and files (+0x34, +0x38)
 * are guest addresses (guest.h); so are the records' +0x0C and +0x10 lists (the
 * files keep their retail layout: model_data.h). The file word field_record_find_from_file_twin and
 * field_record_find_from_file read and fill is such a 32-bit guest address; light_area_mark_targets takes the
 * file and the list as host pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Looks up the record whose key is the input's id (+0x28), trying the current file
 * first (field_record_find_from_file_twin). Found: records the id, bumps the generation, and looks up the
 * record named by the first word of the found record's +0x10 list (field_record_find_from_file,
 * from the found file). With that secondary record it becomes the current record
 * (its file current, stamped with the generation), the found record and file become
 * primary, and, when the input's byte 3 is set, the found record's targets are
 * marked; without it the found record is current and there is no primary. Either
 * way the found record is stamped and the current record's targets are marked
 * (light_area_mark_targets). Not found: ids 0xFFFF, no records, no files.
 */

void light_area_switch_record(void)
{
    u32 container;
    u32 secondary_container;
    LightAreaSwitchRecordTable *table;
    LightAreaSwitchRecordTable *secondary;
    s32 id;
    GuestPtr *container_slot = &(*(FadeLayerCurrent *)&fade_layer_current).primary_owner_38;
    u8 *input = ((u8 *)&fade_layer_request);

    container = *container_slot;
    table = field_record_find_from_file_twin(*(u16 *)(input + 0x28), &container);
    if (table != 0) {
        LightAreaSwitchRecordList *entries = HOST(table->entries_10);

        (*(FadeLayerCurrent *)&fade_layer_current).target = *(u16 *)(input + 0x28);
        (*(FadeLayerCurrent *)&fade_layer_current).generation_3C++;
        if (entries->count_00 > 0) {
            id = entries->first_04;
        } else {
            id = -1;
        }
        if ((u16)id != 0xFFFF) {
            secondary_container = container;
            secondary = field_record_find_from_file((u16)id, &secondary_container);
        } else {
            secondary = 0;
        }
        if (secondary != 0) {
            (*(FadeLayerCurrent *)&fade_layer_current).secondary_id = secondary->id_04;
            (*(FadeLayerCurrent *)&fade_layer_current).container_30 = GUEST(secondary);
            *container_slot = secondary_container;
            secondary->generation_34 = (*(FadeLayerCurrent *)&fade_layer_current).generation_3C;
            (*(FadeLayerCurrent *)&fade_layer_current).primary_2C = GUEST(table);
            (*(FadeLayerCurrent *)&fade_layer_current).secondary_owner_34 = container;
            if ((s8)((u8 *)&fade_layer_request)[3] != 0) {
                light_area_mark_targets((*(FadeLayerCurrent *)&fade_layer_current).generation_3C, HOST(container), HOST(table->targets_0C));
            }
        } else {
            (*(FadeLayerCurrent *)&fade_layer_current).secondary_id = *(u16 *)(input + 0x28);
            (*(FadeLayerCurrent *)&fade_layer_current).primary_2C = 0;
            (*(FadeLayerCurrent *)&fade_layer_current).container_30 = GUEST(table);
            (*(FadeLayerCurrent *)&fade_layer_current).secondary_owner_34 = 0;
            *container_slot = container;
        }
        table->generation_34 = (*(FadeLayerCurrent *)&fade_layer_current).generation_3C;
        light_area_mark_targets((*(FadeLayerCurrent *)&fade_layer_current).generation_3C, HOST(*container_slot),
                    HOST(((LightAreaSwitchRecordTable *)HOST((*(FadeLayerCurrent *)&fade_layer_current).container_30))->targets_0C));
    } else {
        (*(FadeLayerCurrent *)&fade_layer_current).target = 0xFFFF;
        (*(FadeLayerCurrent *)&fade_layer_current).secondary_id = 0xFFFF;
        (*(FadeLayerCurrent *)&fade_layer_current).container_30 = 0;
        (*(FadeLayerCurrent *)&fade_layer_current).primary_2C = 0;
        *container_slot = 0;
        (*(FadeLayerCurrent *)&fade_layer_current).secondary_owner_34 = 0;
    }
}

/* --- 0x800D2E60: step the field light area each frame --- */

/*
 * Departure from the decomp: the registry node has its host layout (field_lookup.h), and the files keep their
 * retail layout, so their records word is a guest address (guest.h, model_data.h).
 * The fade module's state is shared with its other units (decision 0008: extern,
 * not a private copy); the layers have no pointers and keep their retail layout.
 * The player (a 0x270-byte actor payload) keeps its retail layout, so its collision
 * slot (+0x1B8) holds a guest address, read through HOST(); the collision node keeps
 * the view the decomp declares.
 * Port rule: preserve retail ABI and data assumptions (see the development notes and
 * src/game/include/field_lookup.h); Decision 0008 and Decision 0009 (actor layout).
 *
 * Steps the colour tweens (fade_layer_tween_step). When the input layer is active: refreshes
 * the fog colour pair when it changed (boot_store_three_words), takes its mode and tween values,
 * follows the player's light target when enabled, and when the light level or kind
 * changed stamps every registered record's +0x34 with the generation minus one and
 * switches the light area (light_area_switch_record); an unset target clears the area. Then steps
 * the two fade channels and copies the input's flag and readiness.
 */

static inline void step_channel(s32 index)
{
    s32 before;
    s32 after;

    switch (fade_waves.state_00[index]) {
    case 0:
        break;
    case 1:
        if (fade_waves.channels_04[index].count_14 > 0) {
            if (fade_waves.channels_04[index].count_14 == 1) {
                fade_waves.channels_04[index].value_00 = fade_waves.channels_04[index].target_04;
                if (0.0f >= fade_waves.channels_04[index].target_04) {
                    fade_waves.channels_04[index].step_10 = 0;
                    *(f32 *)(live_camera + 0x3C + index * 8) = 0.0f;
                    fade_waves.channels_04[index].angle_0C = 0;
                    fade_waves.state_00[index] = 0;
                }
            } else {
                fade_waves.channels_04[index].value_00 +=
                    (fade_waves.channels_04[index].target_04 - fade_waves.channels_04[index].value_00) /
                    (f32)fade_waves.channels_04[index].count_14;
            }
            fade_waves.channels_04[index].count_14--;
        }
        if (fade_waves.channels_04[index].step_10 > 0) {
            fade_waves.channels_04[index].angle_0C += fade_waves.channels_04[index].step_10;
            *(s32 *)(live_camera + 0x40 + index * 8) = fade_waves.channels_04[index].angle_0C;
            *(f32 *)(live_camera + 0x3C + index * 8) =
                fade_waves.channels_04[index].value_00 * (3.0517578e-5f * (f32)game_rand());
        }
        break;
    case 2:
        before = angle_difference_wrapped(fade_waves.channels_04[index].angle_0C, 0x4000);
        fade_waves.channels_04[index].angle_0C += fade_waves.channels_04[index].step_10;
        after = angle_difference_wrapped(fade_waves.channels_04[index].angle_0C, 0x4000);
        if ((before ^ after) < 0) {
            fade_waves.channels_04[index].value_00 *= fade_waves.channels_04[index].factor_08;
            if (0.01f >= fade_waves.channels_04[index].value_00) {
                *(f32 *)(live_camera + 0x3C + index * 8) = 0.0f;
                fade_waves.channels_04[index].step_10 = 0;
                fade_waves.channels_04[index].angle_0C = 0;
                fade_waves.state_00[index] = 0;
            }
        }
        if (fade_waves.channels_04[index].step_10 > 0) {
            *(s32 *)(live_camera + 0x40 + index * 8) = fade_waves.channels_04[index].angle_0C;
            *(f32 *)(live_camera + 0x3C + index * 8) = fade_waves.channels_04[index].value_00;
        }
        break;
    }
}

void light_area_step(void)
{
    LookupNode *node;
    LightAreaStepBlock *block;
    LightAreaStepRecord *record;
    s32 remaining;
    s32 value;
    s32 mode;
    u16 id;

    fade_layer_tween_step();
    if ((*(LightAreaStepLayer *)&fade_layer_request).flag_00 == 1) {
        if ((*(LightAreaStepLayer *)&fade_layer_current).flag_00 == 0 || (*(LightAreaStepLayer *)&fade_layer_current).pair_08.word_00 != (*(LightAreaStepLayer *)&fade_layer_request).pair_08.word_00 ||
            (*(LightAreaStepLayer *)&fade_layer_current).pair_08.word_04 != (*(LightAreaStepLayer *)&fade_layer_request).pair_08.word_04) {
            boot_store_three_words((*(LightAreaStepLayer *)&fade_layer_request).pair_08.word_00, (*(LightAreaStepLayer *)&fade_layer_request).pair_08.word_00, (*(LightAreaStepLayer *)&fade_layer_request).pair_08.word_04);
        }
        mode = (*(LightAreaStepLayer *)&fade_layer_request).mode_01;
        field_fog_enabled = mode;
        if (mode != 0) {
            (*(LightAreaStepLayer *)&fade_layer_current).word_10 = (*(LightAreaStepLayer *)&fade_layer_request).word_10;
            (*(LightAreaStepLayer *)&fade_layer_current).float_18 = (*(LightAreaStepLayer *)&fade_layer_request).float_18;
            (*(LightAreaStepLayer *)&fade_layer_current).float_20 = (*(LightAreaStepLayer *)&fade_layer_request).float_20;
            (*(LightAreaStepLayer *)&fade_layer_current).mode_01 = (*(LightAreaStepLayer *)&fade_layer_request).mode_01;
            (*(LightAreaStepLayer *)&fade_layer_current).float_1C = (*(LightAreaStepLayer *)&fade_layer_request).float_1C;
            (*(LightAreaStepLayer *)&fade_layer_current).float_24 = (*(LightAreaStepLayer *)&fade_layer_request).float_24;
        }
        (*(LightAreaStepLayer *)&fade_layer_current).pair_08 = (*(LightAreaStepLayer *)&fade_layer_request).pair_08;
        if ((*(LightAreaStepLayer *)&fade_layer_request).enabled_02 != 0 && player_actor != 0 && player_actor->collision != 0) {
            id = ((struct LightAreaStepTarget *)HOST(player_actor->collision))->id_2A;
            if (id != 0xFFFF) {
                (*(LightAreaStepLayer *)&fade_layer_request).target_28 = id;
            }
        }
        (*(LightAreaStepLayer *)&fade_layer_current).enabled_02 = (*(LightAreaStepLayer *)&fade_layer_request).enabled_02;
        if ((*(LightAreaStepLayer *)&fade_layer_request).level_04 != 0 && (*(LightAreaStepLayer *)&fade_layer_request).target_28 != 0xFFFF) {
            if ((*(LightAreaStepLayer *)&fade_layer_current).flag_00 == 0 || (*(LightAreaStepLayer *)&fade_layer_current).kind_03 != (*(LightAreaStepLayer *)&fade_layer_request).kind_03 ||
                (*(LightAreaStepLayer *)&fade_layer_current).level_04 != (*(LightAreaStepLayer *)&fade_layer_request).level_04 ||
                (*(LightAreaStepLayer *)&fade_layer_current).target_28 != (*(LightAreaStepLayer *)&fade_layer_request).target_28) {
                if ((*(LightAreaStepLayer *)&fade_layer_current).kind_03 != (*(LightAreaStepLayer *)&fade_layer_request).kind_03 ||
                    (*(LightAreaStepLayer *)&fade_layer_current).level_04 != (*(LightAreaStepLayer *)&fade_layer_request).level_04) {
                    value = (*(LightAreaStepLayer *)&fade_layer_current).count_3C - 1;
                    for (node = field_data_registry; node != 0; node = node->next_30) {
                        block = node->block_04;
                        if (block != 0 && (remaining = block->count_00) > 0) {
                            record = HOST(block->records_04);
                            do {
                                remaining--;
                                record_mark(&record->value_34, value);
                                record++;
                            } while (remaining > 0);
                        }
                    }
                }
                light_area_switch_record();
            }
        } else if ((*(LightAreaStepLayer *)&fade_layer_request).target_28 == 0xFFFF) {
            (*(LightAreaStepLayer *)&fade_layer_current).target_28 = 0xFFFF;
            (*(LightAreaStepLayer *)&fade_layer_request).field_30 = 0;
            (*(LightAreaStepLayer *)&fade_layer_current).field_2A = 0xFFFF;
            (*(LightAreaStepLayer *)&fade_layer_current).field_30 = 0;
        }
        (*(LightAreaStepLayer *)&fade_layer_current).kind_03 = (*(LightAreaStepLayer *)&fade_layer_request).kind_03;
        (*(LightAreaStepLayer *)&fade_layer_current).level_04 = (*(LightAreaStepLayer *)&fade_layer_request).level_04;
        step_channel(0);
        step_channel(1);
    }
    (*(LightAreaStepLayer *)&fade_layer_current).flag_00 = (*(LightAreaStepLayer *)&fade_layer_request).flag_00;
    if ((*(LightAreaStepLayer *)&fade_layer_request).flag_00 != 0 && (*(LightAreaStepLayer *)&fade_layer_current).level_04 != 0) {
        (*(LightAreaStepLayer *)&fade_layer_current).ready_06 = 1;
    } else {
        (*(LightAreaStepLayer *)&fade_layer_current).ready_06 = 0;
    }
}

/* --- 0x800D3464: reset the fade layer module --- */

/* The fade module's private state, held together in one section base by
 * retail (translation-unit-local objects). */

/* Matching-only emission-order aid: the retail unit lays its objects out in
 * this order because earlier functions of the unit touch them first; the
 * selector drops this helper's text. */
void *fade_layer_reset_state(u32 which)
{
    if (which == 0) {
        return &fade_waves;
    }
    if (which == 1) {
        return &(*(FadeLayerTweens *)&fade_layer_tweens);
    }
    if (which == 2) {
        return &(*(FadeLayerResetLayer *)&fade_layer_request);
    }
    return &(*(FadeLayerResetLayer *)&fade_layer_current);
}

/*
 * fade_layer_reset: reset the fade layer module.
 *
 * Game: puts both layer records, the tweens and the two wave channels in their idle state.
 * In: none.
 * Out: none.
 * Side effects: writes the module's state and live_camera +0x3C.
 * Confirmed: read from the code and the decompiled source; not traced in a run
 */
void fade_layer_reset(void)
{
    (*(FadeLayerTweens *)&fade_layer_tweens).steps = 0;
    (*(FadeLayerTweens *)&fade_layer_tweens).mode = 0;
    (*(FadeLayerResetLayer *)&fade_layer_current).flag_00 = 0;
    (*(FadeLayerResetLayer *)&fade_layer_current).kind_03 = 0;
    (*(FadeLayerResetLayer *)&fade_layer_current).enabled_02 = 0;
    (*(FadeLayerResetLayer *)&fade_layer_current).ready_06 = 1;
    (*(FadeLayerResetLayer *)&fade_layer_request).flag_00 = 0;
    (*(FadeLayerResetLayer *)&fade_layer_request).level_04 = 0;
    (*(FadeLayerResetLayer *)&fade_layer_request).kind_03 = 0;
    (*(FadeLayerResetLayer *)&fade_layer_current).level_04 = 0;
    (*(FadeLayerResetLayer *)&fade_layer_current).pair_08.word_04 = 0xFF000000;
    (*(FadeLayerResetLayer *)&fade_layer_current).pair_08.word_00 = 0xFF000000;
    (*(FadeLayerResetLayer *)&fade_layer_request).pair_08.word_04 = 0xFF000000;
    (*(FadeLayerResetLayer *)&fade_layer_request).pair_08.word_00 = 0xFF000000;
    (*(FadeLayerResetLayer *)&fade_layer_current).mode_01 = 0;
    (*(FadeLayerResetLayer *)&fade_layer_request).mode_01 = 0;
    (*(FadeLayerResetLayer *)&fade_layer_current).word_10 = 0xFFFF0000;
    (*(FadeLayerResetLayer *)&fade_layer_request).word_10 = 0xFF000000;
    (*(FadeLayerResetLayer *)&fade_layer_current).float_18 = -1.0f;
    (*(FadeLayerResetLayer *)&fade_layer_request).float_18 = -1.0f;
    (*(FadeLayerResetLayer *)&fade_layer_current).float_1C = 0.0f;
    (*(FadeLayerResetLayer *)&fade_layer_request).float_1C = 0.0f;
    (*(FadeLayerResetLayer *)&fade_layer_current).float_24 = 1.0f;
    (*(FadeLayerResetLayer *)&fade_layer_request).float_24 = 1.0f;
    (*(FadeLayerResetLayer *)&fade_layer_current).float_20 = -65536.0f;
    (*(FadeLayerResetLayer *)&fade_layer_request).float_20 = -65536.0f;
    (*(FadeLayerResetLayer *)&fade_layer_current).target_28 = 0xFFFF;
    (*(FadeLayerResetLayer *)&fade_layer_request).target_28 = 0xFFFF;
    (*(FadeLayerResetLayer *)&fade_layer_current).field_2A = 0xFFFF;
    (*(FadeLayerResetLayer *)&fade_layer_request).field_2A = 0xFFFF;
    (*(FadeLayerResetLayer *)&fade_layer_current).field_30 = 0;
    (*(FadeLayerResetLayer *)&fade_layer_current).field_2C = 0;
    (*(FadeLayerResetLayer *)&fade_layer_request).field_30 = 0;
    (*(FadeLayerResetLayer *)&fade_layer_current).field_38 = 0;
    (*(FadeLayerResetLayer *)&fade_layer_current).field_34 = 0;
    (*(FadeLayerResetLayer *)&fade_layer_request).field_38 = 0;
    (*(FadeLayerResetLayer *)&fade_layer_current).count_3C = -1;
    fade_waves.state_00[1] = 0;
    fade_waves.state_00[0] = 0;
    fade_waves.channels_04[1].target_04 = 0.0f;
    fade_waves.channels_04[1].value_00 = 0.0f;
    fade_waves.channels_04[0].target_04 = 0.0f;
    fade_waves.channels_04[0].value_00 = 0.0f;
    fade_waves.channels_04[1].step_10 = 0;
    fade_waves.channels_04[1].angle_0C = 0;
    fade_waves.channels_04[0].step_10 = 0;
    fade_waves.channels_04[0].angle_0C = 0;
    fade_waves.channels_04[1].count_14 = 0;
    fade_waves.channels_04[0].count_14 = 0;
    (*(LightAreaStepOutputs *)&live_camera).outputs_3C[1].value_00 = 0.0f;
    (*(LightAreaStepOutputs *)&live_camera).outputs_3C[0].value_00 = 0.0f;
    (*(FadeLayerResetLayer *)&fade_layer_request).flag_00 = 1;
    (*(FadeLayerResetLayer *)&fade_layer_request).level_04 = 1;
}
