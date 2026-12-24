/*
 * status_gauge: the status gauge: its payload and its two-digit value..
 */

#include "task.h"
#include "guest.h"
#include "widescreen_pin.h" /* skies: --widescreen edge pins */
#include "vec3f.h"

typedef float f32;
typedef signed char s8;
typedef unsigned char u8;
typedef signed int s32;
typedef signed short s16;
typedef unsigned int u32;

typedef struct ShipStatusGaugeTaskRoot {
    u8 pad_00[0x18];
    u8 field_18;
    char field_19;
    u8 pad_1a[0x16];
    void **field_28;
} ShipStatusGaugeTaskRoot;

typedef struct ShipStatusGaugeStateStepInner {
    u8 field_00;
    s8 field_01;
    u8 pad_02[2];
    f32 field_04;
    f32 field_08;
    int field_0c;
} ShipStatusGaugeStateStepInner;

typedef struct ShipStatusGaugeStateStepPayload {
    u8 pad_00[0x14];
    f32 field_14;
    f32 field_18;
} ShipStatusGaugeStateStepPayload;

typedef struct ShipStatusGaugeStateStepResource {
    ShipStatusGaugeStateStepPayload *field_00;
} ShipStatusGaugeStateStepResource;

typedef struct ShipStatusGaugeStateStepRoot {
    u8 pad_00[0x24];
    ShipStatusGaugeStateStepInner *field_24;
    ShipStatusGaugeStateStepResource *field_28;
} ShipStatusGaugeStateStepRoot;

typedef f32 ShipCompassDialStepMatrix[4][4];

typedef struct ShipCompassDialStepDial {
    u8 pad_00[4];
    f32 angle_04;
    f32 value_08;
} ShipCompassDialStepDial;

typedef struct ShipCompassDialStepNeedle {
    u8 pad_00[0x14];
    f32 x_14;
    f32 y_18;
} ShipCompassDialStepNeedle;

typedef struct ShipCompassDialStepSlot {
    ShipCompassDialStepNeedle *needle_00;
} ShipCompassDialStepSlot;

typedef struct ShipCompassDialStepOwner {
    u8 pad_00[0x24];
    ShipCompassDialStepDial *dial_24;
    ShipCompassDialStepSlot *slot_28;
} ShipCompassDialStepOwner;

typedef struct DrawPayload {
    u8 pad_00[4];
    f32 field_04;
    u8 pad_08[4];
    f32 field_0c;
    u8 pad_10[4];
    u32 field_14;
} DrawPayload;

typedef struct DrawResource {
    u8 pad_00[4];
    GuestPtr payload; /* DrawPayload[] */
    u8 pad_08[0x0c];
    f32 field_14;
    f32 field_18;
} DrawResource;

typedef struct DrawArg {
    DrawResource *list;
    f32 field_04;
    f32 field_08;
    u32 flags;
    u32 mode;
    f32 field_14;
    f32 field_18;
} DrawArg;

typedef struct NumberArg {
    s16 field_00;
    s16 field_02;
    s8 field_04;
    u8 pad_05[3];
    f32 field_08;
    f32 field_0c;
    u32 color;
} NumberArg;

typedef struct Inner {
    s8 field_00;
    s8 field_01;
    u8 pad_02[2];
    f32 field_04;
    f32 field_08;
    int field_0c;
    int field_10;
    int field_14;
    int field_18;
    f32 field_1c;
    int field_20;
    f32 field_24;
    f32 field_28;
    f32 field_2c;
    u32 field_30;
    f32 field_34;
    u32 field_38;
    f32 field_3c;
    f32 field_40;
    s8 field_44;
} Inner;

typedef struct Root {
    u8 pad_00[0x24];
    Inner *inner;
    DrawResource **resources;
} Root;

typedef struct ShipStatusGaugeDrawValuePayload {
    unsigned char pad_00[0x14];
    u32 field_14;
} ShipStatusGaugeDrawValuePayload;

typedef struct ShipStatusGaugeDrawValueResource {
    unsigned char pad_00[4];
    GuestPtr field_04; /* ShipStatusGaugeDrawValuePayload[] */
    unsigned char pad_08[0x0c];
    f32 field_14;
    f32 field_18;
} ShipStatusGaugeDrawValueResource;

typedef struct ShipStatusGaugeDrawValueArg {
    s16 field_00;
    s16 field_02;
    s8 field_04;
    unsigned char pad_05[3];
    f32 field_08;
    f32 field_0c;
    u32 field_10;
} ShipStatusGaugeDrawValueArg;

typedef struct ShipStatusGaugeDrawValueDrawArg {
    ShipStatusGaugeDrawValueResource *list;
    f32 field_04;
    f32 field_08;
    u32 flags;
    u32 mode;
    f32 field_14;
    f32 field_18;
} ShipStatusGaugeDrawValueDrawArg;

typedef struct ShipStatusGaugeAnimateBarGauge {
    u8 pad_00[0x14];
    s32 mode_14;
    s32 phase_18;
    f32 step_1C;
    s32 counter_20;
    f32 max_24;
    f32 current_28;
    f32 target_2C;
    u32 color_30;
    f32 width_34;
    u32 color_38;
    f32 width_3C;
} ShipStatusGaugeAnimateBarGauge;

_Static_assert(__builtin_offsetof(ShipStatusGaugeTaskRoot, field_18) == __builtin_offsetof(SkiesTask, flags), "flags at +0x18 (task.h)");
_Static_assert(__builtin_offsetof(ShipStatusGaugeTaskRoot, field_19) == __builtin_offsetof(SkiesTask, state), "state at +0x19 (task.h)");
_Static_assert(__builtin_offsetof(ShipStatusGaugeTaskRoot, field_28) == __builtin_offsetof(SkiesTask, slots[1]), "retail +0x28 is task slot 1, host +0x30 (task.h)");
_Static_assert(__builtin_offsetof(DrawResource, payload) == 0x04, "a sprite group's entries word is retail +0x04 (sprite.h)");
_Static_assert(__builtin_offsetof(DrawResource, field_14) == 0x14, "a sprite group's origin is retail +0x14 (sprite.h)");
_Static_assert(__builtin_offsetof(DrawPayload, field_14) == 0x14, "an entry's colour is retail +0x14 (sprite.h)");
_Static_assert(__builtin_offsetof(Inner, field_44) == 0x44, "the gauge payload is at retail offsets (ship_status_gauge_init_payload)");
_Static_assert(__builtin_offsetof(ShipStatusGaugeDrawValueResource, field_04) == 0x04, "a sprite group's entries word is retail +0x04 (sprite.h)");
_Static_assert(__builtin_offsetof(ShipStatusGaugeDrawValueResource, field_14) == 0x14, "a sprite group's origin is retail +0x14 (sprite.h)");
_Static_assert(__builtin_offsetof(ShipStatusGaugeDrawValuePayload, field_14) == 0x14, "an entry's colour is retail +0x14 (sprite.h)");

extern void *ship_hud_sprites2;
extern char *ship_status_gauge;
extern SkiesTask *ship_fade_overlay;
extern const char ship_status_gauge_draw_text;
extern const char ship_status_gauge_draw_number_format;

extern void ship_draw_sprite_group_context_f0(DrawArg *);
extern int ship_command_wheel_get_entry6_variant(void);
extern void *sprite_file_find_group(void *table, int index);
extern void *arena_allocate_tracked(int size);
extern void text_queue_at_position(int, int, const char *);
extern void text_add_debug_line(int, int, const char *, ...);
extern void text_style_set_scales(f32, f32);
extern void text_style_set_depth(f32);
extern f32 text_style_get_depth(void);
extern void render_matrix_transform_point(ShipCompassDialStepMatrix matrix, Vec3f *in, Vec3f *out);
extern void render_matrix_rotate_about_axis(ShipCompassDialStepMatrix matrix, Vec3f *axis, s32 angle);
extern void render_matrix_set_identity(ShipCompassDialStepMatrix matrix);

void ship_status_gauge_init_payload(void);
void ship_status_gauge_task(ShipStatusGaugeTaskRoot *root);
int ship_status_gauge_state_step(void);
void ship_compass_dial_step(int step_wide);
void ship_status_gauge_draw(void);
void ship_status_gauge_draw_value(ShipStatusGaugeDrawValueArg *arg);
void *ship_gauge_digit_resource(int digit_wide);
void ship_status_gauge_animate_bar(void);
void ship_fade_overlay_set_state(int value_wide);
void ship_fade_overlay_request_shutdown(void);

/* --- 0x8012AF54: initialise the status gauge payload --- */

/*
 * Departure from the decomp: the
 * gauge task's slot 0 (its payload) is at host +0x28, as the host header (task.h) has
 * it, where the decomp reads retail +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * Writes the gauge payload's defaults (ship_status_gauge slot 0): shown and enabled bytes,
 * the scale constant in its float fields, 3 at +0x10, the other words 0, the zero
 * float at +0x40 and -1 at +0x44.
 */

void ship_status_gauge_init_payload(void) {
    int zero = 0;
    int one = 1;
    int three = 3;
    int minus_one = -1;
    f32 zero_float = 1.0f;
    f32 scale = 0.0f;

    *(char *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x00) = zero;
    *(char *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x01) = one;
    *(f32 *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x04) = scale;
    *(f32 *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x08) = scale;
    *(int *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x0c) = zero;
    *(int *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x10) = three;
    *(int *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x14) = zero;
    *(int *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x18) = zero;
    *(f32 *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x1c) = scale;
    *(int *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x20) = zero;
    *(f32 *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x24) = scale;
    *(f32 *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x28) = scale;
    *(f32 *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x2c) = scale;
    *(int *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x30) = zero;
    *(f32 *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x34) = scale;
    *(int *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x38) = zero;
    *(f32 *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x3c) = scale;
    *(f32 *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x40) = zero_float;
    *(s8 *)((char *)((SkiesTask *)ship_status_gauge)->slots[0] + 0x44) = minus_one;
}

/* --- 0x8012B054: status gauge task callback --- */

/*
 * Departure from the decomp: the resource
 * table is task slot 1, retail +0x28, which the host header (task.h) puts at +0x30;
 * the decomp's `u8 pad_1a[0x0e]` put it at +0x28, on slot 0 (the gauge payload). The
 * table holds the nine resources (sprite_file_find_group) as host pointers, as its readers
 * ship_status_gauge_state_step, ship_compass_dial_step and ship_status_gauge_draw index it; the decomp stored them as u32
 * words (truncating them on the host) in a 0x24-byte block, so the block is 9 pointers
 * wide.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header).
 *
 * State 0/0xFE allocates the resource table and loads the nine gauge resources, then
 * runs the gauge (ship_status_gauge_state_step) in state 1 until it finishes; state 2 goes to 0xFF,
 * which sets the kill flag 0x40.
 */

void ship_status_gauge_task(ShipStatusGaugeTaskRoot *root) {
    switch (root->field_19) {
    case 0:
    case 254:
        (*(ShipStatusGaugeTaskRoot * *)&ship_status_gauge)->field_28 = arena_allocate_tracked(9 * sizeof(void *));
        (*(ShipStatusGaugeTaskRoot * *)&ship_status_gauge)->field_28[0] = sprite_file_find_group(ship_hud_sprites2, 8);
        (*(ShipStatusGaugeTaskRoot * *)&ship_status_gauge)->field_28[1] = sprite_file_find_group(ship_hud_sprites2, 0);
        (*(ShipStatusGaugeTaskRoot * *)&ship_status_gauge)->field_28[2] = sprite_file_find_group(ship_hud_sprites2, 1);
        (*(ShipStatusGaugeTaskRoot * *)&ship_status_gauge)->field_28[3] = sprite_file_find_group(ship_hud_sprites2, 2);
        (*(ShipStatusGaugeTaskRoot * *)&ship_status_gauge)->field_28[4] = sprite_file_find_group(ship_hud_sprites2, 3);
        (*(ShipStatusGaugeTaskRoot * *)&ship_status_gauge)->field_28[5] = sprite_file_find_group(ship_hud_sprites2, 4);
        (*(ShipStatusGaugeTaskRoot * *)&ship_status_gauge)->field_28[6] = sprite_file_find_group(ship_hud_sprites2, 5);
        (*(ShipStatusGaugeTaskRoot * *)&ship_status_gauge)->field_28[7] = sprite_file_find_group(ship_hud_sprites2, 6);
        (*(ShipStatusGaugeTaskRoot * *)&ship_status_gauge)->field_28[8] = sprite_file_find_group(ship_hud_sprites2, 7);
        root->field_19 = 1;
        break;
    case 1:
        if (ship_status_gauge_state_step() == 0) {
            root->field_19 = 2;
        }
        break;
    case 2:
        root->field_19 = (u8)-1;
        break;
    case 255:
        root->field_18 |= 0x40;
        break;
    }
}

/* --- 0x8012B1D8: advance the gauge task's state record --- */

/*
 * ship_status_gauge_state_step: advance the gauge task's state record.
 *
 * Game: state 0 clears the inner counter; the later states run and finish, as the decompiled source.
 * In: as the decompiled source.
 * Out: none.
 * Side effects: writes the state.
 * Confirmed: read from the decompiled source; not traced in a run
 */
int ship_status_gauge_state_step(void) {
    ShipStatusGaugeStateStepInner *inner = (*(ShipStatusGaugeStateStepRoot * *)&ship_status_gauge)->field_24;

    switch ((s8)inner->field_01) {
    case 0:
        inner->field_0c = 0;
        break;
    case 1:
        (*(ShipStatusGaugeStateStepRoot * *)&ship_status_gauge)->field_28->field_00->field_14 = 84.0f;
        (*(ShipStatusGaugeStateStepRoot * *)&ship_status_gauge)->field_28->field_00->field_18 = 37.0f;
        (*(ShipStatusGaugeStateStepRoot * *)&ship_status_gauge)->field_24->field_04 = 0.0f;
        (*(ShipStatusGaugeStateStepRoot * *)&ship_status_gauge)->field_24->field_08 = 0.0f;
        if ((*(ShipStatusGaugeStateStepRoot * *)&ship_status_gauge) != 0) {
            (*(ShipStatusGaugeStateStepRoot * *)&ship_status_gauge)->field_24->field_01 = 0;
        }
        (*(ShipStatusGaugeStateStepRoot * *)&ship_status_gauge)->field_24->field_0c = 0;
        break;
    case 2:
        inner->field_0c += 1;
        ship_compass_dial_step(-1);
        inner = (*(ShipStatusGaugeStateStepRoot * *)&ship_status_gauge)->field_24;
        if (inner->field_0c >= 3) {
            if ((*(ShipStatusGaugeStateStepRoot * *)&ship_status_gauge) != 0) {
                (*(ShipStatusGaugeStateStepRoot * *)&ship_status_gauge)->field_24->field_01 = 0;
            }
            (*(ShipStatusGaugeStateStepRoot * *)&ship_status_gauge)->field_24->field_0c = 0;
        }
        break;
    default:
        break;
    }

    ship_status_gauge_animate_bar();
    if ((s8)(*(ShipStatusGaugeStateStepRoot * *)&ship_status_gauge)->field_24->field_00 == 0) {
        ship_status_gauge_draw();
    }
    return 1;
}

/* --- 0x8012B308: turn the compass dial by a number of notches --- */

/*
 * ship_compass_dial_step: turn the compass dial by a number of notches.
 *
 * Game: adds -43.5 * step / 3 degrees to the dial angle and rotates the needle sprite about the
 *   dial centre.
 * In: the step.
 * Out: none.
 * Side effects: writes the dial.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_compass_dial_step(int step_wide)
{ s8 step = (s8)step_wide; /* skies: narrowed on entry, as on PowerPC */
    ShipCompassDialStepMatrix matrix;
    Vec3f in;
    Vec3f out;
    Vec3f axis;
    ShipCompassDialStepNeedle *needle;
    f32 angle;

    angle = (-43.5f * (f32)step) / 3.0f;
    (*(ShipCompassDialStepOwner * *)&ship_status_gauge)->dial_24->angle_04 += angle;
    axis.x = 0.0f;
    axis.y = 0.0f;
    axis.z = 1.0f;
    needle = (*(ShipCompassDialStepOwner * *)&ship_status_gauge)->slot_28->needle_00;
    in.x = (19.0f + needle->x_14) - 51.0f;
    in.y = (19.0f + needle->y_18) - 57.0f;
    in.z = 0.0f;
    render_matrix_set_identity(matrix);
    render_matrix_rotate_about_axis(matrix, &axis, (s32)(182.04444885253906f * angle));
    render_matrix_transform_point(matrix, &in, &out);
    needle->x_14 = 51.0f + (out.x - 19.0f);
    needle->y_18 = 57.0f + (out.y - 19.0f);
    (*(ShipCompassDialStepOwner * *)&ship_status_gauge)->dial_24->value_08 =
        (f32)(s32)(182.04444885253906f * (-40.46666717529297f + (*(ShipCompassDialStepOwner * *)&ship_status_gauge)->dial_24->angle_04));
}

/* --- 0x8012B47C: draw the status gauge --- */

#define PAYLOAD(list) ((DrawPayload *)HOST((list)->payload))

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Departure from the decomp: the sprite groups
 * sprite_file_find_group returns are game data at retail layout (src/game/include/sprite.h), so a group's
 * entries word (+0x04) is a guest address, read through HOST(), and an entry's colour
 * (+0x14) is a u32; the decomp's views declared both pointers, which put the group's
 * origin at host +0x1C/+0x20 and the colour at host +0x18. The gauge payload (task slot
 * 0) keeps its retail layout (ship_status_gauge_init_payload writes it by retail offset), so the colour
 * words at +0x30 and +0x38 are u32, not pointers that moved +0x34 .. +0x44.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws the gauge's nine groups (group 0 picked by the gauge mode, 4 and 5 with their
 * bars stretched by the payload's lengths and tinted by its colours), then the value in
 * a colour graded by its ratio to the maximum (ship_status_gauge_draw_value) and the "/ max" caption.
 */

/*
 * ship_status_gauge_draw: draw the ship battle's top gauge.
 * Game: the spirit gauge across the top of a ship battle: the orb and its dial at the
 *   left, the bar, its fill and end cap, the value and "/ max".
 * In: none (the gauge task ship_status_gauge).
 * Out: nothing.
 * Side effects: draws the gauge as described above. With --widescreen the orb, the
 *   value and the bar's left end are drawn at the wide frame's left side, the cap at
 *   its right, and the bar between (x 120 to 600) stretches across, its fill keeping
 *   its share (skies_widescreen_pin_span; port only, off by default).
 * Confirmed: the s35 replay's first ship battle (frames 30665-31440) at 4:3, 16:9 and
 *   21:9; docs/widescreen.md "Edge pinning".
 */
void ship_status_gauge_draw(void) {
    const int skies_pin = skies_widescreen_pin_span(120.0f, 600.0f); /* skies: --widescreen edge pin */
    DrawArg draw;
    NumberArg number;
    DrawResource *base;
    f32 saved_x;
    f32 saved_y;
    f32 value;
    f32 ratio;
    f32 coordinate;
    f32 old_scale;
    u8 red;
    u8 green;
    u8 alpha;
    u8 blue;
    s16 number_x;
    s16 number_y;
    int i;

    for (i = 0; i < 9; i++) {
        if (i == 0) {
            switch ((*(Root * *)&ship_status_gauge)->inner->field_10) {
            case 0:
                draw.list = sprite_file_find_group(ship_hud_sprites2, 0x10);
                break;
            case 1:
                draw.list = sprite_file_find_group(ship_hud_sprites2, 0x0e);
                break;
            case 2:
                draw.list = sprite_file_find_group(ship_hud_sprites2, 0x0c);
                break;
            case 3:
                draw.list = sprite_file_find_group(ship_hud_sprites2, 0x0b);
                break;
            case 4:
                draw.list = sprite_file_find_group(ship_hud_sprites2, 0x0f);
                break;
            case 5:
                draw.list = sprite_file_find_group(ship_hud_sprites2, 0x0d);
                break;
            case 6:
                if (ship_command_wheel_get_entry6_variant() == 0) {
                    draw.list = sprite_file_find_group(ship_hud_sprites2, 0x8c);
                } else {
                    draw.list = sprite_file_find_group(ship_hud_sprites2, 0x8d);
                }
                break;
            case 7:
                draw.list = sprite_file_find_group(ship_hud_sprites2, 0x11);
                break;
            default:
                draw.list = sprite_file_find_group(ship_hud_sprites2, 0x8d);
                break;
            }
            saved_x = draw.list->field_14;
            saved_y = draw.list->field_18;
            draw.list->field_14 = (*(Root * *)&ship_status_gauge)->resources[i]->field_14;
            draw.list->field_18 = (*(Root * *)&ship_status_gauge)->resources[i]->field_18;
            draw.field_04 = -1.3f + 0.0001f * (f32)i;
            draw.field_08 = (*(Root * *)&ship_status_gauge)->inner->field_08;
            draw.flags = 0;
            draw.mode = 0;
            draw.field_14 = 1.0f;
            draw.field_18 = 1.0f;
        } else if (i == 4) {
            draw.list = (*(Root * *)&ship_status_gauge)->resources[i];
            saved_x = draw.list->field_14;
            saved_y = draw.list->field_18;
            draw.field_04 = -1.3f + 0.0001f * (f32)i;
            draw.field_08 = 0.0f;
            draw.flags = 0;
            draw.mode = 1;
            draw.field_14 = 1.0f;
            draw.field_18 = 1.0f;
            PAYLOAD(draw.list)->field_0c = PAYLOAD(draw.list)->field_04 + (*(Root * *)&ship_status_gauge)->inner->field_34;
            PAYLOAD(draw.list)->field_14 = (*(Root * *)&ship_status_gauge)->inner->field_30;
        } else if (i == 5) {
            draw.list = (*(Root * *)&ship_status_gauge)->resources[i];
            base = (*(Root * *)&ship_status_gauge)->resources[4];
            saved_x = draw.list->field_14;
            saved_y = draw.list->field_18;
            draw.list->field_14 = base->field_14 + PAYLOAD(base)->field_0c;
            draw.field_04 = -1.3f + 0.0001f * (f32)i;
            draw.field_08 = 0.0f;
            draw.flags = 0;
            draw.mode = 1;
            draw.field_14 = 1.0f;
            draw.field_18 = 1.0f;
            PAYLOAD(draw.list)->field_0c = PAYLOAD(draw.list)->field_04 + (*(Root * *)&ship_status_gauge)->inner->field_3c;
            PAYLOAD(draw.list)->field_14 = (*(Root * *)&ship_status_gauge)->inner->field_38;
        } else {
            draw.list = (*(Root * *)&ship_status_gauge)->resources[i];
            saved_x = draw.list->field_14;
            saved_y = draw.list->field_18;
            draw.field_04 = -1.3f + 0.0001f * (f32)i;
            draw.field_08 = 1.0f;
            draw.flags = 0;
            draw.mode = 0;
            draw.field_14 = 1.0f;
            draw.field_18 = 1.0f;
        }
        ship_draw_sprite_group_context_f0(&draw);
        draw.list->field_14 = saved_x;
        draw.list->field_18 = saved_y;
    }

    if ((*(Root * *)&ship_status_gauge)->inner->field_14 == 1) {
        value = (*(Root * *)&ship_status_gauge)->inner->field_28;
        (*(Root * *)&ship_status_gauge)->inner->field_40 = 1.0f;
    } else {
        value = (*(Root * *)&ship_status_gauge)->inner->field_2c;
        if ((*(Root * *)&ship_status_gauge)->inner->field_28 != (*(Root * *)&ship_status_gauge)->inner->field_2c) {
            (*(Root * *)&ship_status_gauge)->inner->field_40 +=
                (f32)(*(Root * *)&ship_status_gauge)->inner->field_44 / 15.0f;
            if ((*(Root * *)&ship_status_gauge)->inner->field_40 <= 0.0f ||
                1.0f < (*(Root * *)&ship_status_gauge)->inner->field_40) {
                (*(Root * *)&ship_status_gauge)->inner->field_44 *= -1;
            }
        } else {
            (*(Root * *)&ship_status_gauge)->inner->field_40 = 1.0f;
            (*(Root * *)&ship_status_gauge)->inner->field_44 = -1;
        }
    }

    ratio = value / (*(Root * *)&ship_status_gauge)->inner->field_24;
    if (ratio > 0.5f) {
        alpha = 0xfa;
        blue = 0x20;
        red = (u8)((int)(376.0f * (1.0f - ratio)) + 0x20);
        green =
            (u8)(0xfa - (int)(100.0f * (1.0f - ratio)));
    } else {
        alpha = 0xfa;
        blue = 0x20;
        red = (u8)((int)(30.0f *
                         (1.0f - 2.0f * ratio)) +
                   0xdc);
        green = (u8)(0xc8 -
                     (int)(168.0f *
                           (1.0f - 2.0f * ratio)));
    }

    number_x = 0x23;
    number_y = 0x28;
    number.field_00 = number_x;
    number.field_02 = number_y;
    number.field_04 = (s8)value;
    coordinate = -1.3f + 0.0001f * (f32)i;
    number.field_08 = coordinate;
    number.field_0c = (*(Root * *)&ship_status_gauge)->inner->field_40;
    number.color = ((u32)alpha << 24) + ((u32)red << 16) + ((u32)green << 8) + blue;
    ship_status_gauge_draw_value(&number);

    old_scale = text_style_get_depth();
    text_style_set_depth(coordinate);
    text_style_set_scales(1.0f, 1.0f);
    text_queue_at_position(0x45, 0x28, &ship_status_gauge_draw_text);
    text_add_debug_line(0x51, 0x28, &ship_status_gauge_draw_number_format,
                (int)(*(Root * *)&ship_status_gauge)->inner->field_24);
    text_style_set_depth(old_scale);
    skies_widescreen_pin(skies_pin);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8012BAA8: draw the status gauge's two-digit value --- */

/*
 * Departure from the decomp: the
 * digit sprite groups ship_gauge_digit_resource returns (sprite_file_find_group) are game data at retail layout
 * (src/game/include/sprite.h), so a group's entries word (+0x04) is a guest address, read through
 * HOST(), and an entry's colour (+0x14) is a u32; the decomp's views declared both
 * pointers, which put the origin at host +0x1C/+0x20 and stored the colour as 8 bytes over
 * +0x18. The request's colour (+0x10) is the u32 its only caller ship_status_gauge_draw fills.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws the tens digit (when not 0) and the units digit 16 units to its right, each
 * tinted with the request's colour, at the request's depth and alpha (ship_draw_sprite_group_context_f0).
 */

void ship_status_gauge_draw_value(ShipStatusGaugeDrawValueArg *arg) {
    ShipStatusGaugeDrawValueResource *resource;
    ShipStatusGaugeDrawValueDrawArg draw;
    s8 digit;

    digit = arg->field_04 / 10;
    if (digit > 0) {
        resource = ((ShipStatusGaugeDrawValueResource * (*)(s8))ship_gauge_digit_resource)(digit);
        draw.list = resource;
        resource->field_14 = arg->field_00;
        draw.list->field_18 = arg->field_02;
        ((ShipStatusGaugeDrawValuePayload *)HOST(draw.list->field_04))->field_14 = arg->field_10;
        draw.field_04 = arg->field_08;
        draw.field_08 = 0.0f;
        draw.flags = 0;
        draw.mode = 0;
        draw.field_14 = 1.0f;
        draw.field_18 = arg->field_0c;
        ship_draw_sprite_group_context_f0(&draw);
    }

    digit = arg->field_04 % 10;
    resource = ((ShipStatusGaugeDrawValueResource * (*)(s8))ship_gauge_digit_resource)(digit);
    draw.list = resource;
    resource->field_14 = arg->field_00 + 16;
    draw.list->field_18 = arg->field_02;
    ((ShipStatusGaugeDrawValuePayload *)HOST(draw.list->field_04))->field_14 = arg->field_10;
    draw.field_04 = arg->field_08;
    draw.field_08 = 0.0f;
    draw.flags = 0;
    draw.mode = 0;
    draw.field_14 = 1.0f;
    draw.field_18 = arg->field_0c;
    ship_draw_sprite_group_context_f0(&draw);
}

/* --- 0x8012BC48: pick the gauge's resource of a digit --- */

/*
 * ship_gauge_digit_resource: pick the gauge's resource of a digit.
 *
 * Game: maps 0 to 9 to resources 0x21 to 0x2A; anything else gives 0x21.
 * In: the digit (8-bit).
 * Out: the resource.
 * Side effects: none.
 * Confirmed: read from the decompiled source; not traced in a run
 */
void *ship_gauge_digit_resource(int digit_wide) { s8 digit = (s8)digit_wide; /* skies: narrowed on entry, as on PowerPC */
    switch (digit) {
    case 0:
        return sprite_file_find_group(ship_hud_sprites2, 0x21);
    case 1:
        return sprite_file_find_group(ship_hud_sprites2, 0x22);
    case 2:
        return sprite_file_find_group(ship_hud_sprites2, 0x23);
    case 3:
        return sprite_file_find_group(ship_hud_sprites2, 0x24);
    case 4:
        return sprite_file_find_group(ship_hud_sprites2, 0x25);
    case 5:
        return sprite_file_find_group(ship_hud_sprites2, 0x26);
    case 6:
        return sprite_file_find_group(ship_hud_sprites2, 0x27);
    case 7:
        return sprite_file_find_group(ship_hud_sprites2, 0x28);
    case 8:
        return sprite_file_find_group(ship_hud_sprites2, 0x29);
    case 9:
        return sprite_file_find_group(ship_hud_sprites2, 0x2A);
    default:
        return sprite_file_find_group(ship_hud_sprites2, 0x21);
    }
}

/* --- 0x8012BD34: animate the status gauge bar --- */

/*
 * ship_status_gauge_animate_bar: animate the status gauge bar.
 *
 * Game: steps the gauge record of ship_status_gauge: clamps current and target, moves current toward
 *   target and updates the bar widths and colours.
 * In: none.
 * Out: none.
 * Side effects: writes the gauge.
 * Confirmed: the decompiled source, which titles it so; not traced in a run
 */
void ship_status_gauge_animate_bar(void)
{
    ShipStatusGaugeAnimateBarGauge *gauge;
    f32 step;
    f32 max;
    f32 target;
    f32 current;
    f32 width;
    f32 delta;
    s32 counter;

    gauge = ((ShipStatusGaugeAnimateBarGauge *)TASK_SLOT0(*(SkiesTask * *)&ship_status_gauge));
    max = gauge->max_24;
    current = gauge->current_28;
    target = gauge->target_2C;
    step = gauge->step_1C;
    counter = gauge->counter_20;
    if (current > max) {
        current = max;
    }
    if (current < 0.0f) {
        current = 0.0f;
    }
    if (target > max) {
        target = max;
    }
    if (target < 0.0f) {
        target = 0.0f;
    }
    width = gauge->width_34;
    delta = gauge->width_3C;
    if (gauge->mode_14 == 1) {
        switch (gauge->phase_18) {
        case 0:
            step = target - current;
            step /= 30.0f;
            width = 500.0f * (current / max);
            delta = 0.0f;
            gauge->step_1C = step;
            ((ShipStatusGaugeAnimateBarGauge *)TASK_SLOT0(*(SkiesTask * *)&ship_status_gauge))->phase_18 = 1;
            break;
        case 1:
            counter++;
            if ((f32)counter > 30.0f) {
                gauge->phase_18 = 2;
                current = target;
                counter = 0;
                step = 0.0f;
            }
            current += step;
            width = 500.0f * (current / max);
            delta = 0.0f;
            break;
        case 2:
            gauge->mode_14 = 0;
            break;
        }
        if (step >= 0.0f) {
            if (target < current) {
                current = target;
            }
        } else {
            if (target > current) {
                current = target;
            }
        }
    } else {
        width = 500.0f * (target / max);
        delta = 500.0f * ((current - target) / max);
    }
    ((ShipStatusGaugeAnimateBarGauge *)TASK_SLOT0(*(SkiesTask * *)&ship_status_gauge))->max_24 = max;
    ((ShipStatusGaugeAnimateBarGauge *)TASK_SLOT0(*(SkiesTask * *)&ship_status_gauge))->target_2C = target;
    ((ShipStatusGaugeAnimateBarGauge *)TASK_SLOT0(*(SkiesTask * *)&ship_status_gauge))->current_28 = current;
    ((ShipStatusGaugeAnimateBarGauge *)TASK_SLOT0(*(SkiesTask * *)&ship_status_gauge))->counter_20 = counter;
    if (width - (f32)(s16)width >= 0.5f) {
        ((ShipStatusGaugeAnimateBarGauge *)TASK_SLOT0(*(SkiesTask * *)&ship_status_gauge))->width_34 = 1.0f + (f32)(s16)width;
    } else {
        ((ShipStatusGaugeAnimateBarGauge *)TASK_SLOT0(*(SkiesTask * *)&ship_status_gauge))->width_34 = (f32)(s16)width;
    }
    if (delta - (f32)(s16)delta > 0.5f) {
        ((ShipStatusGaugeAnimateBarGauge *)TASK_SLOT0(*(SkiesTask * *)&ship_status_gauge))->width_3C = 1.0f + (f32)(s16)delta;
    } else {
        ((ShipStatusGaugeAnimateBarGauge *)TASK_SLOT0(*(SkiesTask * *)&ship_status_gauge))->width_3C = (f32)(s16)delta;
    }
    ((ShipStatusGaugeAnimateBarGauge *)TASK_SLOT0(*(SkiesTask * *)&ship_status_gauge))->color_30 = 0xFF20E820;
    ((ShipStatusGaugeAnimateBarGauge *)TASK_SLOT0(*(SkiesTask * *)&ship_status_gauge))->color_38 = 0xFFE82020;
}

/* --- 0x8012C048: sets the fade overlay state (payload byte 1 of ship_fade_overlay), read by ship_fade_state_update --- */

/* Sets the fade overlay state (payload byte 1 of ship_fade_overlay), read by
 * ship_fade_state_update: 18 fade in to 0.4, 22 fade out and hide. */
void ship_fade_overlay_set_state(int value_wide) { u8 value = (u8)value_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *state = ship_fade_overlay;

    if (state != 0) {
        ((u8 *)TASK_SLOT0(state))[1] = value;
    }
}

/* --- 0x8012C060: requests shutdown of the fade overlay task (state 2 -> 0xFF -> flag 0x40) --- */

/* Requests shutdown of the fade overlay task (state 2 -> 0xFF -> flag 0x40). */
void ship_fade_overlay_request_shutdown(void) {
    (*(char * *)&ship_fade_overlay)[0x19] = 2;
}
