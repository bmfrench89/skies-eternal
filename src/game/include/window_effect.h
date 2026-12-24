/*
 * The status windows' effect tasks: the digit tasks status_window_spawn_digit_tasks spawns and the icon
 * tasks status_window_draw_layout spawns, run by the callbacks in effect_task_callbacks (retail image:
 * window_effect_popping_icon_task, window_effect_sweeping_icon_row_task, window_effect_pulsing_icon_task, window_effect_digit_task, then 0; window_effect_task_by_index indexes it)
 * and by window_effect_fading_copy_task, the child that window_effect_digit_task and window_effect_popping_icon_task spawn with a copy of
 * their payload. Port rule: preserve retail ABI and data assumptions (see
 * the development notes); Decision 0009 (task header); Decision 0010 (private payloads).
 *
 * - The payload (retail 0x60 bytes, task slot 0) is private to these units: the two
 *   creators, the five callbacks and window_effect_set_sprite_frame, which fills its frame. No other unit
 *   reads it and no retail stride holds it, so it takes the host layout, sized with
 *   sizeof (0x78): the window and texture list are host pointers, and the sprite record
 *   at retail +0x0C is sprite_draw_record's host SpriteRecord (sprite.h), with its texture
 *   list at +0x18 and its frame table at +0x20 pointing at the payload's own frame
 *   record (retail +0x2C), which window_effect_set_sprite_frame stored through a 32-bit word on retail.
 *   The decomp's views disagreed: the creators' put the depth at host +0x50 and the
 *   kind at +0x66 in a 0x60-byte block, the callbacks' the frame pointer at +0x30.
 * - The window is the status window, battle (battle_status_window_create_or_reset) or field (ship_gauge_window_create), in
 *   the one host shape battle_status_window_create_or_reset sets: retail layout up to +0x1F4, the owner task a
 *   host pointer at +0x1F8 (retail +0x1F4), and retail +0x1F8..+0x203 at host
 *   +0x200..+0x20B, so the effect timer retail +0x1FC is at host +0x204.
 */

#ifndef SKIES_OVERRIDE_WINDOW_EFFECT_H
#define SKIES_OVERRIDE_WINDOW_EFFECT_H

#include "guest.h"
#include "sprite.h" /* also s16, u8, s32, u32, f32 */

/* One of a box's eight items: an icon and its place. */
typedef struct WindowItem {
    u32 color_00;
    f32 x_04;
    f32 y_08;
    u8 pad_0C[0x0E];
    s16 id_1A;                  /* the icon's number in its texture name */
    u8 pad_1C[0x02];
    s16 type_1E;
    u8 pad_20[0x02];
    u8 alpha_22;
    u8 pad_23;
} WindowItem;

_Static_assert(sizeof(WindowItem) == 0x24, "an item keeps its retail 0x24 bytes");

/* The box a window draws (retail layout; the window's +0x78). */
typedef struct WindowBox {
    char text_00[0x10];
    f32 x_10;
    f32 y_14;
    f32 text_x_18;
    f32 text_y_1C;
    GuestPtr font_20;           /* the texture list of the name strip */
    WindowItem items_24[8];
    u8 pad_144[0x28];
    f32 fill_16C;               /* the gauge's fill */
    f32 depth_170;
    s16 index_174;
    s16 style_176;
    u8 alpha_178;
    u8 pad_179[0x03];
} WindowBox;

_Static_assert(sizeof(WindowBox) == 0x17C, "a box keeps its retail 0x17C bytes");

/* The status window (battle_status_window_create_or_reset's BattleStatusWindowCreateOrResetObjView): retail layout up to +0x1F4, then
 * the host tail. */
typedef struct StatusWindow {
    u32 flags_00;
    u8 pad_04[0x0C];
    s16 icon_10;
    s16 kind_12;
    u8 pad_14[0x2E];
    s16 timer_42;
    u8 pad_44[0x06];
    s16 mode_4A;
    u8 pad_4C[0x2C];
    WindowBox box_78;           /* its text position is +0x90, its items +0x9C */
    void *owner_1F8;            /* retail +0x1F4: the owner task */
    s16 kind_200;               /* retail +0x1F8 */
    s16 blink_202;              /* retail +0x1FA */
    s16 timer_204;              /* retail +0x1FC */
    u8 pad_206[0x0A];
} StatusWindow;

_Static_assert(__builtin_offsetof(StatusWindow, box_78) == 0x78 &&
                   __builtin_offsetof(StatusWindow, box_78.text_x_18) == 0x90 &&
                   __builtin_offsetof(StatusWindow, box_78.items_24) == 0x9C,
               "the box and its items keep retail +0x78 and +0x9C");
_Static_assert(__builtin_offsetof(StatusWindow, owner_1F8) == 0x1F8, "battle_status_window_create_or_reset's host owner");
_Static_assert(__builtin_offsetof(StatusWindow, blink_202) == 0x202, "battle_status_window_create_or_reset's host tail");
_Static_assert(__builtin_offsetof(StatusWindow, timer_204) == 0x204, "retail +0x1FC after the host owner");
_Static_assert(sizeof(StatusWindow) == 0x210, "battle_status_window_create_or_reset allocates 0x210 host bytes");

/* An item's position (x at +0x04, y at +0x08) as the icon effects anchor on it. */
#define EFFECT_ANCHOR(window, slot) ((f32 *)((u8 *)(window) + (slot) * 0x24 + 0x9C))

/* The effect payload, host layout (retail offsets in the comments). */
typedef struct WindowEffect {
    StatusWindow *window_00;    /* retail +0x00 */
    void *textures_08;          /* retail +0x04: the texture list */
    s32 image_10;               /* retail +0x08: texture index, -1 for none */
    u32 pad_14;
    SpriteRecord sprite_18;     /* retail +0x0C, 0x20 bytes: x, y, z, scale, angle, list, frames */
    SpriteFrame frame_40;       /* retail +0x2C */
    f32 alpha_54;               /* retail +0x40 */
    f32 phase_58;               /* retail +0x44 */
    f32 depth_5C;               /* retail +0x48 */
    u8 pad_60[0x02];            /* retail +0x4C */
    s16 delay_62;               /* retail +0x4E */
    s16 wait_64;                /* retail +0x50 */
    s16 digit_66;               /* retail +0x52 */
    s16 slot_68;                /* retail +0x54 */
    u8 pad_6A[0x06];            /* retail +0x56 */
    s16 count_70;               /* retail +0x5C */
    s16 kind_72;                /* retail +0x5E */
    u8 pad_74[0x04];
} WindowEffect;

_Static_assert(__builtin_offsetof(WindowEffect, sprite_18) == 0x18, "the sprite record is 8-aligned");
_Static_assert(__builtin_offsetof(WindowEffect, frame_40) == 0x40, "the frame follows the host sprite record");
_Static_assert(sizeof(WindowEffect) == 0x78, "the effect payload is 0x78 host bytes");

/* The child's event (window_effect_fading_copy_task's slot 1), 0x10 bytes in both layouts. */
typedef struct WindowEffectEvent {
    f32 first;
    f32 second;
    f32 third;
    s16 kind;
    s16 duration;
} WindowEffectEvent;

_Static_assert(sizeof(WindowEffectEvent) == 0x10, "the event is 0x10 bytes");

#endif
