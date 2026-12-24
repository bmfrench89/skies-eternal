/*
 * panel_records: menu panel records and their transitions.
 */

#include "guest.h"
#include "task.h"
#include "resource_root.h"
#include "panel_record.h"
#include "vec3f.h"
#include "sprite.h"

typedef unsigned char u8;

typedef unsigned short u16;
typedef float f32;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef unsigned int u32;

typedef struct ResourcePair {
    s8 first;
    u8 second;
} ResourcePair;

typedef struct ShopReleaseChildTaskSlotInner {
    char pad0[0x1f8];
    GuestPtr slots[19];
} ShopReleaseChildTaskSlotInner;

typedef struct MenuDrawNumberSpritesDraw {
    SpriteGroup *list;
    f32 z;
    f32 rgb;
    f32 alpha;
    void *resource;
    u32 color_source;
    u16 flags;
} MenuDrawNumberSpritesDraw;

typedef struct MenuDrawNumberSpritesGlyph {
    u16 slot;
    u16 index;
} MenuDrawNumberSpritesGlyph;

typedef struct EventDescriptor {
    float first;
    float second;
    float depth;
    float third;
    float fourth;
    u32 mode;
    void *callback;
    u32 *callback_template;
} EventDescriptor;

_Static_assert(__builtin_offsetof(ShopReleaseChildTaskSlotInner, slots) == 0x1F8, "the state's task words start at +0x1F8");

extern u32 textured_sprite_template[5];
extern const MenuDrawNumberSpritesGlyph number_sprite_glyphs[];
extern ResourcePair panel_slide_sounds[];
extern unsigned char menu_texture_list;
extern char menu_draw_mode_number_text[8];

extern void sprite_draw_record(void *sprite, int frame, int mode, float depth);
extern void menu_sprites_draw_list_at(MenuDrawNumberSpritesDraw *draw, f32 *position);
extern SpriteGroup *sprite_file_find_group(void *resource, s32 index);
extern float screen_depth_map_range(float value);
extern void text_queue_number(s32 x, s32 y, s32 mode, u32 packed);
extern void text_queue_at_position(s32 x, s32 y, char *text);
extern void sound_effect_play(int first, int enabled, int second);
extern void task_release(void *resource);
extern void texture_cache_release_list(void *resource, int mode);
extern void texture_cache_register_list(void* object);

void panel_record_finish_animation(PanelRecord *record);
void panel_record_step(PanelRecord *record);
void panel_record_set_animation_state(PanelRecord *record, int state_wide, int delay_wide);
s32 panel_record_is_animating(PanelRecord *record);
void panel_record_update_corners(PanelRecord *record);
void panel_record_start_two_axis(PanelRecord *record, int duration_wide, int sound_wide, f32 target_x, f32 target_y);
s32 panel_record_start_if_target_changed(PanelRecord *record, int duration_wide, int sound_wide, f32 target);
void panel_record_start_transition(PanelRecord *record, int duration_wide, int sound_wide, f32 target);
void panel_record_start_y_move(PanelRecord *record, int duration_wide, int sound_wide, f32 target);
void panel_record_reset_to_lower(PanelRecord *record);
void panel_record_reset_to_upper(PanelRecord *record);
int panel_record_step_size(PanelRecord *record, int direction_wide);
int panel_record_step_size_and_brightness(PanelRecord *record, int direction_wide);
void panel_record_empty_stub(void);
void shop_release_child_task_slot(SkiesTask *owner, int index_wide);
void menu_draw_mode_number(s32 mode, u32 packed, f32 x, f32 y);
void menu_draw_number_sprites_at(void *object, int first, int second, float x, float y, float z, float value);
void menu_draw_number_sprites(f32 rgb, f32 *origin, u32 flags, int count_wide, u32 value);
void menu_draw_sprite_with_texture_table(float first, float second, float value);
void menu_texture_table_set(void);
void menu_texture_table_release(void);

/* --- 0x801C30E0: finish a panel record's animation at once --- */

static inline void panel_record_finish_animation_hide(PanelRecord *record)
{
    record->half_width = 0.0f;
    record->half_height = 0.0f;
    record->visible = 0;
    if (record->dims) {
        record->brightness = 0.7f;
    }
}

static inline void panel_record_finish_animation_show(PanelRecord *record)
{
    record->half_width = 12.0f;
    record->half_height = 4.0f;
    record->visible = 1;
    if (record->dims) {
        record->brightness = 1.0f;
    }
}

static inline void panel_record_finish_animation_settle(PanelRecord *record)
{
    record->x = record->target_x;
    record->y = record->target_y;
    record->step_y = 0.0f;
    record->step_x = 0.0f;
    record->slide_frames = 0;
    record->state = 0;
}

/*
 * panel_record_finish_animation: finish a panel record's animation at once.
 *
 * Game: skips a window's opening, closing or sliding to its end state: hidden or shown at full
 *   size, at its target position.
 * In: record.
 * Out: none.
 * Side effects: clears the delay and writes the end state of the current animation.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void panel_record_finish_animation(PanelRecord *record)
{
    if (record == 0) {
        return;
    }
    record->delay = 0;
    switch (record->state) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        break;
    case 5:
    case 6:
    case 7:
    case 8:
        panel_record_finish_animation_hide(record);
        panel_record_finish_animation_settle(record);
        break;
    case 10:
    case 11:
    case 12:
    case 13:
        panel_record_finish_animation_show(record);
        panel_record_finish_animation_settle(record);
        break;
    case 15:
    case 16:
        panel_record_finish_animation_settle(record);
        break;
    case 20:
        panel_record_finish_animation_hide(record);
        record->state = 0;
        break;
    case 21:
        panel_record_finish_animation_show(record);
        record->state = 0;
        break;
    case 22:
        record->state = 0;
        break;
    case 23:
        record->state = 0;
        break;
    case 24:
        record->state = 0;
        break;
    case 25:
        record->state = 0;
        break;
    }
}

/* --- 0x801C3274: step a panel record's animation --- */

/*
 * panel_record_step: step a panel record's animation.
 *
 * Game: every menu window is a panel record that opens (grows), slides to a target and closes
 *   (shrinks); this advances it one frame, waiting out a delay first and playing the record's
 *   menu sound when a slide starts.
 * In: record.
 * Out: none.
 * Side effects: moves the position by its step, grows or shrinks the box (panel_record_step_size_and_brightness,
 *   panel_record_step_size) and advances the state.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run; the lesson "the level-up panels" and the shop screens exercise it in runs
 */
void panel_record_step(PanelRecord *record) {
    int complete;

    if (record == 0) {
        return;
    }

    if (record->delay != 0) {
        record->delay -= 1;
        return;
    }

    switch (record->state) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        break;
    case 5:
        if (panel_record_step_size_and_brightness(record, 1) != 0) {
            record->state += 1;
        }
        break;
    case 6:
        if (record->slide_sound < 27 && record->slide_sound != -1) {
            sound_effect_play(panel_slide_sounds[record->slide_sound].first, 1,
                        (s8)panel_slide_sounds[record->slide_sound].second);
        }
        record->state += 1;
        /* fall through */
    case 7:
        if (record->slide_frames == 0) {
            complete = 1;
            record->x = record->target_x;
            record->y = record->target_y;
            record->step_y = 0.0f;
            record->step_x = 0.0f;
        } else {
            complete = 0;
            record->x += record->step_x;
            record->y += record->step_y;
            record->slide_frames -= 1;
        }
        if (complete != 0) {
            record->state += 1;
        }
        break;
    case 8:
        if (panel_record_step_size_and_brightness(record, 0) != 0) {
            record->state = 0;
        }
        break;
    case 9:
        break;
    case 10:
        if (panel_record_step_size_and_brightness(record, 0) != 0) {
            record->state += 1;
        }
        break;
    case 11:
        if (record->slide_sound < 27 && record->slide_sound != -1) {
            sound_effect_play(panel_slide_sounds[record->slide_sound].first, 1,
                        (s8)panel_slide_sounds[record->slide_sound].second);
        }
        record->state += 1;
        /* fall through */
    case 12:
        if (record->slide_frames == 0) {
            complete = 1;
            record->x = record->target_x;
            record->y = record->target_y;
            record->step_y = 0.0f;
            record->step_x = 0.0f;
        } else {
            complete = 0;
            record->x += record->step_x;
            record->y += record->step_y;
            record->slide_frames -= 1;
        }
        if (complete != 0) {
            record->state += 1;
        }
        break;
    case 13:
        if (panel_record_step_size_and_brightness(record, 1) != 0) {
            record->state = 0;
        }
        break;
    case 14:
        break;
    case 15:
        if (record->slide_sound < 27 && record->slide_sound != -1) {
            sound_effect_play(panel_slide_sounds[record->slide_sound].first, 1,
                        (s8)panel_slide_sounds[record->slide_sound].second);
        }
        record->state += 1;
        /* fall through */
    case 16:
        if (record->slide_frames == 0) {
            complete = 1;
            record->x = record->target_x;
            record->y = record->target_y;
            record->step_y = 0.0f;
            record->step_x = 0.0f;
        } else {
            complete = 0;
            record->x += record->step_x;
            record->y += record->step_y;
            record->slide_frames -= 1;
        }
        if (complete != 0) {
            record->state = 0;
        }
        break;
    case 17:
    case 18:
    case 19:
        break;
    case 20:
        if (panel_record_step_size_and_brightness(record, 0) != 0) {
            record->state = 0;
        }
        break;
    case 21:
        if (panel_record_step_size_and_brightness(record, 1) != 0) {
            record->state = 0;
        }
        break;
    case 22:
    case 23:
        break;
    case 24:
        if (panel_record_step_size(record, 0) != 0) {
            record->state = 0;
        }
        break;
    case 25:
        if (panel_record_step_size(record, 1) != 0) {
            record->state = 0;
        }
        break;
    case 26:
        if (panel_record_step_size(record, 0) != 0) {
            record->state = 15;
        }
        break;
    }
}

/* --- 0x801C3618: set a panel record's animation state and timer --- */

/* Sets a panel record's animation state and the delay before it runs. */
void panel_record_set_animation_state(PanelRecord *record, int state_wide, int delay_wide) { s16 state = (s16)state_wide; s16 delay = (s16)delay_wide; /* skies: narrowed on entry, as on PowerPC */
    record->state = state;
    record->delay = delay;
}

/* --- 0x801C3624: whether a panel record is animating --- */

/*
 * Returns 1 while the record's state is nonzero (an animation is running), 0 when it is
 * zero or the record is null. Callers wait for it to reach zero.
 */
s32 panel_record_is_animating(PanelRecord *record) {
    u32 value;

    if (record == 0) {
        return 0;
    }
    /* Branch-free (v != 0): the sign bit of (-v | v). */
    value = record->state;
    return (s32)(((-value) | value) >> 31);
}

/* --- 0x801C3648: work out a panel record's right-hand corners --- */

/*
 * Computes the two right-hand corners of a box from its centre and half size:
 * (x + half_width, y - half_height) and (x + half_width, y + half_height).
 */
/*
 * panel_record_update_corners: work out a panel record's right-hand corners.
 *
 * Game: from the centre and half-size of a window, the two right-hand corners its frame is drawn
 *   to.
 * In: record (the panel record).
 * Out: none.
 * Side effects: writes the corners.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void panel_record_update_corners(PanelRecord *record) {
    record->top_right_x = record->x + record->half_width;
    record->top_right_y = record->y - record->half_height;
    record->bottom_right_x = record->x + record->half_width;
    record->bottom_right_y = record->y + record->half_height;
}

/* --- 0x801C368C: starts a two-axis interpolation --- */

/*
 * Starts a two-axis slide: stores the slide sound and the target and the
 * per-frame steps (target - current) / duration, then the frame count.
 * One-axis forms: panel_record_start_if_target_changed, panel_record_start_transition, panel_record_start_y_move.
 */
void panel_record_start_two_axis(PanelRecord *record, int duration_wide, int sound_wide, f32 target_x, f32 target_y) { u16 duration = (u16)duration_wide; u16 sound = (u16)sound_wide; /* skies: narrowed on entry, as on PowerPC */
    u16 duration_u16 = duration;

    record->slide_sound = sound;
    record->target_x = target_x;
    record->target_y = target_y;
    /* No guard: a zero duration gives infinite/NaN steps. */
    record->step_x = (record->target_x - record->x) / duration_u16;
    record->step_y = (record->target_y - record->y) / duration_u16;
    record->slide_frames = duration;
}

/* --- 0x801C36FC: start a panel transition if its target changed --- */

s32 panel_record_start_if_target_changed(PanelRecord *record, int duration_wide,
                 int sound_wide, f32 target) { u16 duration = (u16)duration_wide; u16 sound = (u16)sound_wide; /* skies: narrowed on entry, as on PowerPC */
    if (record == 0) {
        return 0;
    }
    if (record->target_x == target) {
        return 0;
    }

    record->target_y = record->y;
    record->step_y = 0.0f;
    record->slide_sound = sound;
    record->target_x = target;
    record->step_x =
        (record->target_x - record->x) / duration;
    record->slide_frames = duration;
    return 1;
}

/* --- 0x801C377C: start a panel transition --- */

void panel_record_start_transition(PanelRecord *record, int duration_wide,
                 int sound_wide, f32 target) { u16 duration = (u16)duration_wide; u16 sound = (u16)sound_wide; /* skies: narrowed on entry, as on PowerPC */
    record->target_y = record->y;
    record->step_y = 0.0f;
    record->slide_sound = sound;
    record->target_x = target;
    record->step_x =
        (record->target_x - record->x) / duration;
    record->slide_frames = duration;
}

/* --- 0x801C37D4: start a panel record sliding vertically --- */

/*
 * panel_record_start_y_move: start a panel record sliding vertically.
 *
 * Game: slides a window to a new height over a number of frames, keeping its x.
 * In: record (the panel record), duration, sound, target (the y).
 * Out: none.
 * Side effects: sets the target, the step per frame and the frame count.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void panel_record_start_y_move(PanelRecord *record, int duration_wide,
                 int sound_wide, f32 target) { u16 duration = (u16)duration_wide; u16 sound = (u16)sound_wide; /* skies: narrowed on entry, as on PowerPC */
    record->target_x = record->x;
    record->step_x = 0.0f;
    record->slide_sound = sound;
    record->target_y = target;
    record->step_y =
        (record->target_y - record->y) / duration;
    record->slide_frames = duration;
}

/* --- 0x801C382C: resets an animated record to its lower endpoint (closed, not visible) --- */

/*
 * Resets an animated record to its lower endpoint (half size 0, 0, not visible);
 * counterpart of panel_record_reset_to_upper (12, 4, visible).
 */
void panel_record_reset_to_lower(PanelRecord *record) {
    /* lbl_8034BBA8 = 0.0f. */
    f32 value = 0.0f;

    record->half_width = value;
    record->half_height = value;
    record->visible = 0;
    if (record->dims != 0) {
        /* lbl_8034BBAC = 0.7f (panel_record_reset_to_upper uses 1.0f here). */
        record->brightness = 0.7f;
    }
}

/* --- 0x801C3858: set a panel record fully open --- */

/*
 * panel_record_reset_to_upper: set a panel record fully open.
 *
 * Game: the counterpart of panel_record_reset_to_lower: the window at full size and visible, at
 *   full brightness when it dims.
 * In: record.
 * Out: none.
 * Side effects: writes the size, the visible byte and the brightness.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void panel_record_reset_to_upper(PanelRecord *record) {
    record->half_width = 12.0f;
    record->half_height = 4.0f;
    record->visible = 1;
    if (record->dims != 0) {
        record->brightness = 1.0f;
    }
}

/* --- 0x801C3888: grow or shrink a panel record's box --- */

/*
 * panel_record_step_size: grow or shrink a panel record's box.
 *
 * Game: one frame of a window opening (direction 1) or closing (0), size only.
 * In: record, direction.
 * Out: 1 when the end size is reached.
 * Side effects: writes the size and the visible byte.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
int panel_record_step_size(PanelRecord *record, int direction_wide) { u8 direction = (u8)direction_wide; /* skies: narrowed on entry, as on PowerPC */
    if (direction == 1) {
        f32 value = record->half_width;

        if (value >= 12.0f) {
            record->half_width = 12.0f;
            record->half_height = 4.0f;
            record->visible = 1;
            return 1;
        }

        record->half_width = value + 4.0f;
        record->half_height += 1.3333334f;
        return 0;
    }

    {
        f32 value = record->half_width;

        if (value <= 0.0f) {
lower_limit:
            record->half_width = 0.0f;
            record->half_height = 0.0f;
            record->visible = 0;
            return 1;
        }

        record->half_width = value - 4.0f;
        record->half_height -= 1.3333334f;
        if (record->half_width <= 0.0f) {
            goto lower_limit;
        }
    }

    return 0;
}

/* --- 0x801C394C: grow or shrink a panel record's box and brightness --- */

/*
 * panel_record_step_size_and_brightness: grow or shrink a panel record's box and brightness.
 *
 * Game: one frame of a window opening or closing, its brightness following when it dims.
 * In: record, direction.
 * Out: 1 when the end size is reached.
 * Side effects: writes the size, the brightness and the visible byte.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
int panel_record_step_size_and_brightness(PanelRecord *record, int direction_wide) { u8 direction = (u8)direction_wide; /* skies: narrowed on entry, as on PowerPC */
    if (direction == 1) {
        f32 value = record->half_width;

        if (value >= 12.0f) {
            record->half_width = 12.0f;
            record->half_height = 4.0f;
            record->visible = 1;
            if (record->dims != 0) {
                record->brightness = 1.0f;
            }
            return 1;
        }

        record->half_width = value + 4.0f;
        record->half_height += 1.3333334f;
        if (record->dims != 0) {
            record->brightness = record->brightness + 0.1f;
            if (record->brightness >= 1.0f) {
                record->brightness = 1.0f;
            }
        }
        return 0;
    }

    {
        f32 value = record->half_width;

        if (value <= 0.0f) {
lower_limit:
            record->half_width = 0.0f;
            record->half_height = 0.0f;
            record->visible = 0;
            if (record->dims != 0) {
                record->brightness = 0.7f;
            }
            return 1;
        }

        record->half_width = value - 4.0f;
        record->half_height -= 1.3333334f;
        if (record->dims != 0) {
            record->brightness -= 0.1f;
        }
        if (record->half_width <= 0.0f) {
            goto lower_limit;
        }
    }

    return 0;
}

/* --- 0x801C3A8C: empty stub called from many menu units --- */

/* Empty stub called from many menu units. */
void panel_record_empty_stub(void) {
}

/* --- 0x801C3A90: release and clear one child task slot of the shop screen state --- */

/*
 * Departure from the decomp: the state (slot 0 of the screen task shop_screen_create_task creates) keeps
 * its retail layout, as shop_screen_create_task allocates it (0x2C0 bytes) and clears its 19 task
 * words at +0x1F8 + 4 * i; each word holds a task's guest address (guest.h; tasks live
 * in MEM1), read through HOST(). The decomp's view indexed 8-byte host pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0012.
 *
 * Releases the task in slot `index` (task_release) when there is one and clears the
 * slot. No bounds check on index.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void shop_release_child_task_slot(SkiesTask *owner, int index_wide) {
    u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    ShopReleaseChildTaskSlotInner *inner = (ShopReleaseChildTaskSlotInner *)owner->slots[0];
    void *resource = HOST(inner->slots[index]);

    if (resource != 0) {
        task_release(resource);
        inner->slots[index] = 0;
    }
}

/* --- 0x801C3AEC: draw a number, or a prefixed packed number --- */

/*
 * menu_draw_mode_number: draw a number, or a prefixed packed number.
 *
 * Game: the shop's stat numbers: a non-negative mode draws the number as it is; a negative mode
 *   draws a prefix string and then the packed value minus one.
 * In: mode, packed, x, y.
 * Out: none.
 * Side effects: queues text.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void menu_draw_mode_number(s32 mode, u32 packed, f32 x, f32 y)
{
    u32 id;

    if (mode < 0) {
        text_queue_at_position((s32)x, (s32)y, menu_draw_mode_number_text);
        id = packed & 0xFFF0;
        id = (packed & 0xF) + id;
        id--;
        text_queue_number((s32)(12.0f + x), (s32)y, -mode, (u16)id);
    } else if (mode == 0) {
        text_queue_number((s32)x, (s32)y, mode, packed);
    } else {
        text_queue_number((s32)x, (s32)y, mode, packed);
    }
}

/* --- 0x801C3BFC: draw number sprites at three coordinates --- */

/*
 * menu_draw_number_sprites_at: draw number sprites at three coordinates.
 *
 * Game: a wrapper that packs x, y and z into a vector for menu_draw_number_sprites.
 * In: object, first, second, x, y, z, value.
 * Out: none.
 * Side effects: queues the digits.
 * Confirmed: read from the code and the decompiled source; not
 *   traced in a run
 */
void menu_draw_number_sprites_at(void *object, int first, int second,
                 float x, float y, float z, float value) {
    Vec3f vector;

    vector.x = x;
    vector.y = y;
    vector.z = z;
    ((void (*)(float, Vec3f *, void *, int, int))menu_draw_number_sprites)(value, &vector, object, first, second);
}

/* --- 0x801C3C40: draw a number in digit sprites --- */

#define TABLE(slot) RESOURCE_ROOT_WORD(0x14 + 4 * (slot))

/*
 * Departure from the decomp: the resource
 * root menu_resource_root is ten host pointers (resource_root.h), so the texture list is root
 * word 2 and a glyph's sprite resource root word 5 + its slot, where the decomp's padded
 * view read host +0x08 (word 1) and host +0x18 + 8 x slot (word 3 + slot).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Splits the value into ten decimal digits and draws the low `count` of them from the
 * highest, 12 units apart, each its glyph of the kind (flags & 3) at depth steps of
 * 0.05; leading zeros are skipped unless flags has 0x8000. The units digit is always
 * drawn. A count of 0 or over 10 draws nothing.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Root words 5-8: the four sprite resources. */

void menu_draw_number_sprites(f32 rgb, f32 *origin, u32 flags, int count_wide, u32 value)
{
    u16 count = (u16)count_wide; /* skies: narrowed on entry, as on PowerPC */
    MenuDrawNumberSpritesDraw draw;
    u8 digits[10];
    f32 position[2];
    u8 *digit;
    u32 step;
    u32 limit;
    u32 column;
    s32 visible;
    u32 i;
    u32 kind;
    const MenuDrawNumberSpritesGlyph *glyph;

    draw.flags = 1;
    draw.rgb = rgb;
    draw.alpha = 1.0f;
    visible = (flags & 0x8000) == 0x8000;
    draw.resource = RESOURCE_ROOT_WORD(0x08);
    draw.z = origin[2];
    draw.color_source = 0;
    position[1] = origin[1];
    kind = flags & 3;
    if (count == 0 || count > 10) {
        return;
    }
    digits[9] = value / 1000000000;
    digits[8] = value % 1000000000 / 100000000;
    digits[7] = value % 1000000000 % 100000000 / 10000000;
    digits[6] = value % 1000000000 % 100000000 % 10000000 / 1000000;
    digits[5] = value % 1000000000 % 100000000 % 10000000 % 1000000 / 100000;
    digits[4] = value % 1000000000 % 100000000 % 10000000 % 1000000 % 100000 / 10000;
    digits[3] = value % 1000000000 % 100000000 % 10000000 % 1000000 % 100000 % 10000 / 1000;
    digits[2] = value % 1000000000 % 100000000 % 10000000 % 1000000 % 100000 % 10000 % 1000 / 100;
    digits[1] = value % 1000000000 % 100000000 % 10000000 % 1000000 % 100000 % 10000 % 1000 % 100 / 10;
    digits[0] = value % 1000000000 % 100000000 % 10000000 % 1000000 % 100000 % 10000 % 1000 % 100 % 10;
    limit = count - 1;
    digit = &digits[limit];
    step = limit * 12;
    column = kind * 11;
    for (i = 0; i < limit; i++, digit--, step -= 12) {
        if (visible == 0 && *digit != 0) {
            visible = 1;
        }
        position[0] = origin[0] - (f32)step;
        if (visible) {
            glyph = &number_sprite_glyphs[*digit + column];
            draw.list = sprite_file_find_group(TABLE(glyph->slot), glyph->index);
            menu_sprites_draw_list_at(&draw, position);
            draw.z += 0.05f;
        }
    }
    position[0] = origin[0];
    draw.list = sprite_file_find_group(TABLE(number_sprite_glyphs[digits[0] + column].slot), number_sprite_glyphs[digits[0] + column].index);
    menu_sprites_draw_list_at(&draw, position);
}

/* --- 0x801C3F5C: draw one sprite with the texture table --- */

/*
 * Departure from the decomp: the
 * resource root menu_resource_root is ten host pointers (resource_root.h), so the texture
 * table menu_texture_table_set stores is root word 4 (retail +0x10), where the decomp's raw +0x10
 * read word 2. The record it builds is already the host sprite record (sprite.h).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * When the table is set, draws frame 0 of the template textured_sprite_template with it at the
 * given position (sprite_draw_record, mode 0x20) at the depth screen_depth_map_range makes of `value`.
 */

void menu_draw_sprite_with_texture_table(float first, float second, float value)
{
    EventDescriptor descriptor;
    u32 callback_template[5];
    void *callback;

    callback_template[0] = textured_sprite_template[0];
    callback_template[1] = textured_sprite_template[1];
    callback_template[2] = textured_sprite_template[2];
    callback_template[3] = textured_sprite_template[3];
    callback_template[4] = textured_sprite_template[4];
    callback = RESOURCE_ROOT_WORD(0x10);

    if (callback != 0) {
        descriptor.first = first;
        descriptor.callback = callback;
        descriptor.callback_template = callback_template;
        descriptor.mode = 0;
        descriptor.third = 1.0f;
        descriptor.fourth = 1.0f;
        descriptor.second = second;

        sprite_draw_record(&descriptor, 0, 0x20, screen_depth_map_range(value));
    }
}

/* --- 0x801C3FFC: set the texture table word --- */

/*
 * Departure from the decomp: the resource
 * root menu_resource_root is ten host pointers (resource_root.h), so the table is stored in
 * root word 4 (retail +0x10), where the decomp's raw +0x10 wrote over word 2.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Stores the texture table menu_texture_list in root word 4 and registers its textures
 * (texture_cache_register_list); menu_texture_table_release releases the word.
 */

void menu_texture_table_set(void) {
    void* callback = &menu_texture_list;
    RESOURCE_ROOT_WORD(0x10) = callback;
    texture_cache_register_list(callback);
}

/* --- 0x801C402C: release the texture table word --- */

/*
 * Departure from the decomp: the
 * resource root menu_resource_root is ten host pointers (resource_root.h), so the table
 * menu_texture_table_set stores is root word 4 (retail +0x10), where the decomp's raw +0x10 read
 * word 2.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * When root word 4 is set, releases its textures (texture_cache_release_list, mode 1) and clears it.
 */

void menu_texture_table_release(void) {
    void **slot = &RESOURCE_ROOT_WORD(0x10);

    if (*slot != 0) {
        texture_cache_release_list(*slot, 1);
        *slot = 0;
    }
}
