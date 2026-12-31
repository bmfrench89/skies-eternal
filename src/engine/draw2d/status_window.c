/*
 * status_window: the status window of the battle and the ship battle, the box that
 * shows a name, numbers, item icons and a gauge, and the small effects that play on
 * it.
 *
 * status_window_draw_layout lays a window out by its layout (1 to 10) and draws it: the name strip
 * (status_window_draw_number_strip) on a plain or blinking rectangle (status_window_draw_flat_rect, status_window_draw_gradient_rect, with the
 * blink colours from status_window_choose_blink_colours), numbers in the digit sprite font (status_window_draw_number),
 * item icons (status_window_draw_item_icon) and the gauge (status_window_draw_gauge). Changes are shown by tasks:
 * status_window_spawn_digit_tasks spawns one task per digit of a number (window_effect_digit_task), and status_window_draw_layout
 * spawns the icon effects (popping window_effect_popping_icon_task, sweeping window_effect_sweeping_icon_row_task, pulsing
 * window_effect_pulsing_icon_task), each of which may leave fading copies of itself (window_effect_fading_copy_task). The
 * window, its box and items, and the effect payload are in window_effect.h.
 *
 * Everything here is drawn in the 640x480 screen space.
 *
 * The functions are in retail address order (0x8021BF80 to 0x802205C8) and still
 * carry their address names. A comment that begins "Override for" says what the port
 * changed from the decomp's source.
 */

#include "guest.h"
#include "draw_context.h"
#include "render_texture.h"
#include "task.h"
#include "window_effect.h" /* also s16, u8, s32, u32, f32 */
#include "widescreen_pin.h" /* skies: --widescreen edge pins */
#include "main_mode.h"

typedef signed char s8;
typedef unsigned short u16;
typedef double f64;

/* A vertex of primitive_textured_strip_2d's textured strip. */
typedef struct TexturedVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    u32 color;
} TexturedVertex;

typedef struct Point2 {
    f32 x;
    f32 y;
} Point2;

/* sprite_draw_polygon's polygon as the rectangles here build it: untextured, so the word
 * where its texture coordinates would be is not read. */
typedef struct PolygonPacket {
    Point2 *points;
    u32 *colors;
    int flags;
    int count;
} PolygonPacket;

/* A step of the blink: the two colours it runs between. */
typedef struct ColorStep { s16 to; s16 from; } ColorStep;
typedef struct ColorRGB { u8 channel[3]; } ColorRGB;

/* What a window's icon index names in battle_members; only its flags are read here. */
typedef struct BlinkRecord {
    unsigned char pad_00[0x1C];
    u32 flags_1C;   /* 0x10 plain blink; 4, 8, 0x40 and 1 each add a colour */
} BlinkRecord;

/* Two sizes and four atlas coordinates, as window_effect_set_sprite_frame takes them. */
typedef struct EffectPair {
    s16 first;
    s16 second;
} EffectPair;

typedef struct EffectQuad {
    s16 first;
    s16 second;
    s16 third;
    s16 fourth;
} EffectQuad;

extern const u32 status_number_colors[4];
extern const char status_window_draw_item_icon_format[];
extern void *texture_name_prefixes[];      /* texture name prefixes */
extern void *effect_task_callbacks[];     /* the effect task callbacks */
extern BlinkRecord *battle_members[];
extern void *ship_battle_model;
extern void *task_layer4;
extern s32 main_mode;

extern void *memset(void *destination, int value, unsigned int size);
extern unsigned int strlen(const char *string);
extern void sprite_draw_record(void *sprite, s32 frame, s32 mode, f32 depth);
extern void sprite_draw_polygon(PolygonPacket *packet, int count, int flags, f32 depth);
extern f32 screen_depth_map_range(f32 depth);
extern void words_copy_block(void *, const void *, u32);
extern void *arena_allocate_tracked(u32 size);
extern SkiesTask *task_create_after_parent(SkiesTask *parent, void *callback);
extern SkiesTask *task_set_task(SkiesTask *parent, void *callback);
extern int fn_8025CB24(char *buffer, const char *format, ...);
extern int fn_8025EF88(const char *left, const char *right);
extern int fn_8025F1F4(const char *text);
extern double fn_802623AC(double value);
extern void primitive_textured_strip_2d(const TexturedVertex *vertices, s32 count, s32 enabled);
extern f32 angle_cosine_16bit(s32);
extern f32 angle_sine_16bit(s32);
extern s32 render_texture_bind_current_list(s32 index);
extern s32 render_texture_select_list(void *resource);

void status_window_spawn_digit_tasks(StatusWindow *owner, void *resource, s32 value, int count_wide, int kind_wide, f32 scale);
void status_window_draw_number_strip(int x_wide, int y_wide, TextureList *resource, int index_wide, int alternate, int alpha_wide, f32 depth);
void status_window_draw_gradient_rect(int left_wide, int top_wide, int right_wide, int bottom_wide, u32 *colors, f32 depth);
void status_window_draw_flat_rect(int left_wide, int top_wide, int right_wide, int bottom_wide, u32 color, f32 depth);
void status_window_draw_ui_quad(f32 depth, int x_wide, int y_wide, int alternate_wide, TextureList *resource, int index, int alpha_wide);
void status_window_draw_number(TextureList *resource, f32 depth, int x_wide, int y_wide, int value, int digits_wide, int palette_wide,
                 int alpha_wide);
void status_window_draw_gauge(WindowBox *box, TextureList *resource);
void status_window_draw_item_icon(int x0_wide, int y0_wide, int x1_wide, int y1_wide, TextureList *resource, f32 depth, WindowItem *item,
                 int alternate);
void status_window_blend_blink_colours(u32 *colors, int value_wide, u32 alpha);
void status_window_choose_blink_colours(u32 *colors, int index_wide, int value_wide, u32 alpha);
int status_window_find_texture_by_prefix(TextureList *table, const signed char *name);
void status_window_set_alpha_and_tint(DrawContext *context, int mode_wide, float input);
void window_effect_set_sprite_frame(WindowEffect *state, const EffectPair *pair, const EffectQuad *quad, int mode_wide);
void window_effect_fading_copy_task(SkiesTask *self);
void *window_effect_task_by_index(int index_wide);

/* --- 0x8021BF80: spawn a status window's digit tasks --- */

/*
 * Override for src/matching/fn_8021BF80.c (spawn a status window's digit tasks): each
 * digit task's payload is the host WindowEffect (window_effect.h) that its callback
 * window_effect_digit_task reads, allocated and cleared at its sizeof (0x78) instead of retail
 * 0x60; the decomp's view put the kind at host +0x66 of the 0x60-byte block. The
 * window's owner task is the host pointer at +0x1F8 (battle_status_window_create_or_reset), and the task's
 * payload is its slot 0 (host +0x28, task.h).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010 (private payloads).
 *
 * Spawns one window_effect_digit_task task (effect_task_callbacks[3]) under the window's owner task per
 * decimal digit of `value`, most significant first, each holding the window, the
 * texture list, the index of the digit texture (texture_name_prefixes[1]), its digit, its
 * position, the kind and the depth.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void status_window_spawn_digit_tasks(StatusWindow *owner, void *resource, s32 value, int count_wide, int kind_wide, f32 scale)
{
    s16 count = (s16)count_wide; s16 kind = (s16)kind_wide; /* skies: narrowed on entry, as on PowerPC */
    SkiesTask *task;
    WindowEffect *digit;
    s32 divisor;
    s16 power;
    s32 i;
    s32 j;
    s32 quotient;

    power = count - 1;
    divisor = 1;
    for (i = 0; i < count; i++) {
        task = task_create_after_parent(owner->owner_1F8, window_effect_task_by_index(3));
        task->slots[0] = arena_allocate_tracked(sizeof(WindowEffect));
        memset(task->slots[0], 0, sizeof(WindowEffect));
        digit = task->slots[0];
        digit->window_00 = owner;
        digit->textures_08 = resource;
        digit->image_10 = status_window_find_texture_by_prefix(resource, texture_name_prefixes[1]);
        for (j = 0; j < power; j++) {
            divisor *= 10;
        }
        quotient = value / divisor;
        power--;
        digit->digit_66 = quotient;
        digit->slot_68 = i;
        digit->kind_72 = kind;
        value -= quotient * divisor;
        divisor = 1;
        digit->depth_5C = scale;
    }
}

/* --- 0x8021C0BC: draw a two-tile number strip --- */

/*
 * Override for src/matching/fn_8021C0BC.c (draw a two-tile number strip): the texture
 * list it takes keeps its retail layout {entries, count} (model_data.h; the list
 * battle_member_find_secondary_texture or the battle's status_window_textures names, as texture_cache_register_list, battle_texture_find_by_prefix and
 * render_texture_select_list read it), so its entries word is a guest address and the count is at
 * +0x04; the decomp's `void *` moved the count to host +0x08. This unit only reads the
 * count and hands the list on (render_texture_select_list, status_window_find_texture_by_prefix).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void status_window_draw_number_strip(int x_wide, int y_wide, TextureList *resource, int index_wide, int alternate, int alpha_wide, f32 depth)
{
    /* skies: narrowed on entry, as on PowerPC */
    s16 x = (s16)x_wide;
    s16 y = (s16)y_wide;
    s16 index = (s16)index_wide;
    u8 alpha = (u8)alpha_wide;
    DrawContext context;
    TexturedVertex vertices[4];
    s32 i;
    TexturedVertex *vertex;
    u32 color;
    f32 bottom;

    draw_context_init_default(&context);
    if (alternate != 0) {
        context.blend_source = 8;
        context.blend_destination = 10;
    }
    if (resource != 0) {
        render_texture_select_list(resource);
        {
            s16 resource_index = index;
            u32 count = resource->count_04;
            if (count <= (u16)index) {
                resource_index = (s16)(count - 1);
            }
            render_texture_bind_current_list((s16)resource_index);
        }
    } else {
        return;
    }
    if (draw_context_push(&context) == 0) {
        return;
    }
    color = ((u32)alpha << 24) | 0x00FFFFFF;
    depth = screen_depth_map_range(depth);
    vertex = vertices;
    bottom = 16.0f + (f32)y;
    for (i = 0; i < 2; i++) {
        f32 v_top;
        x += i * 0x40;
        vertex[0].z = depth;
        vertex[0].color = color;
        vertex[1].z = depth;
        vertex[1].color = color;
        vertex[2].z = depth;
        vertex[2].color = color;
        vertex[3].z = depth;
        vertex[3].color = color;
        vertex[0].x = (f32)x;
        vertex[0].y = (f32)y;
        vertex[0].u = 0.0f;
        v_top = 0.003921569f * (f32)((i + 2) * 0x40);
        vertex[0].v = v_top;
        vertex[1].x = (f32)x;
        vertex[1].y = bottom;
        vertex[1].u = 0.0f;
        vertex[1].v = 0.003921569f * (f32)((i + 3) * 0x40 - 1);
        vertex[2].x = (f32)x + (f32)(0x40 / (i + 1));
        vertex[2].y = vertex[0].y;
        vertex[2].u = 0.003921569f * (f32)(0x100 / (i + 1) - 1);
        vertex[2].v = v_top;
        vertex[3].x = vertex[2].x;
        vertex[3].y = vertex[1].y;
        vertex[3].u = vertex[2].u;
        vertex[3].v = vertex[1].v;
        primitive_textured_strip_2d(vertex, 4, 1);
    }
    draw_context_pop(0);
}

/* --- 0x8021C36C: draw a rectangle with four corner colours --- */

void status_window_draw_gradient_rect(int left_wide, int top_wide, int right_wide, int bottom_wide, u32 *colors, f32 depth)
{ s16 left = (s16)left_wide; s16 top = (s16)top_wide; s16 right = (s16)right_wide; s16 bottom = (s16)bottom_wide; /* skies: narrowed on entry, as on PowerPC */
    PolygonPacket packet;
    u32 color_values[4];
    Point2 points[4];

    packet.points = points;
    packet.colors = color_values;
    packet.flags = 0;
    packet.count = 4;

    packet.points[0].x = left;
    packet.points[0].y = top;
    packet.colors[0] = colors[0];
    packet.points[1].x = right;
    packet.points[1].y = top;
    packet.colors[1] = colors[1];
    packet.points[2].x = right;
    packet.points[2].y = bottom;
    packet.colors[2] = colors[2];
    packet.points[3].x = left;
    packet.points[3].y = bottom;
    packet.colors[3] = colors[3];

    sprite_draw_polygon(&packet, 4, 0, screen_depth_map_range(depth));
}

/* --- 0x8021C4D4: draw a rectangle in one colour --- */

void status_window_draw_flat_rect(int left_wide, int top_wide, int right_wide, int bottom_wide, u32 color, f32 depth)
{ s16 left = (s16)left_wide; s16 top = (s16)top_wide; s16 right = (s16)right_wide; s16 bottom = (s16)bottom_wide; /* skies: narrowed on entry, as on PowerPC */
    PolygonPacket packet;
    u32 colors[4];
    Point2 points[4];

    packet.points = points;
    packet.colors = colors;
    packet.flags = 0;
    packet.count = 4;

    packet.points[0].x = left;
    packet.points[0].y = top;
    packet.colors[0] = color;

    packet.points[1].x = right;
    packet.points[1].y = top;
    packet.colors[1] = color;

    packet.points[2].x = right;
    packet.points[2].y = bottom;
    packet.colors[2] = color;

    packet.points[3].x = left;
    packet.points[3].y = bottom;
    packet.colors[3] = color;

    sprite_draw_polygon(&packet, 4, 0, screen_depth_map_range(depth));
}

/* --- 0x8021C62C: lay out and draw a status window by its layout --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Override for src/matching/fn_8021C62C.c (lay out and draw a status window by its
 * layout): the window is battle_status_window_create_or_reset's host window (ship_gauge_window_create's field window has
 * the same shape), retail layout up to +0x1F4, so the box's texture list word
 * (window +0x98, which battle_status_window_task and ship_gauge_window_run copy from +0x74) is a guest
 * address (decision 0008), handed to status_window_draw_number_strip as a host pointer; declared `void *`
 * it moved the box's items and every later field by 4. The owner task stays
 * the host pointer at +0x1F8 and the blink count retail +0x1FA is at host +0x202, as
 * battle_status_window_create_or_reset lays them out. An icon task's payload (retail 0x60 bytes) is the host
 * WindowEffect its callbacks (effect_task_callbacks) read (window_effect.h), allocated and
 * cleared at its sizeof. status_window_spawn_digit_tasks is declared with its definition's parameter
 * order (the depth last), which retail's registers make the same call.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008; Decision 0009; Decision 0010 (private payloads).
 *
 * Draws the window's frame, text, icons and gauge for layouts 1..10 (status_window_draw_gauge for
 * the gauge unless layout 9), spawning icon tasks on blink flags, and the blink
 * timers' resets after them.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Retail sets unused r8 = 0 at C75C/C780/C9FC/CA2C; both frame callees kill it before use. */

static inline void status_window_draw_layout_init_icon(SkiesTask *task, StatusWindow *window, void *resource, f32 depth, int id_wide,
                                         int frame_wide, int slot_wide)
{
    /* skies: narrowed on entry, as on PowerPC */
    s16 id = (s16)id_wide;
    s16 frame = (s16)frame_wide;
    s16 slot = (s16)slot_wide;
    WindowEffect *icon;
    char name[16];

    task->slots[0] = arena_allocate_tracked(sizeof(WindowEffect));
    memset(task->slots[0], 0, sizeof(WindowEffect));
    icon = task->slots[0];
    icon->window_00 = window;
    icon->textures_08 = resource;
    fn_8025CB24(name, "icon3%02d", id);
    icon->image_10 = status_window_find_texture_by_prefix(resource, name);
    icon->delay_62 = frame;
    icon->slot_68 = slot;
    icon->depth_5C = depth;
}

static inline u32 status_window_draw_layout_item_color(WindowBox *box, WindowItem *item)
{
    u8 alpha = (f32)fn_802623AC(item->alpha_22 * (box->alpha_178 / 255.0f));

    return (alpha << 24) | 0xFFFFFF;
}

static inline u8 status_window_draw_layout_part2(StatusWindow *window, WindowBox *box, void *resource)
{
    u8 alpha;

    if (window->kind_12 != 9) {
        status_window_draw_gauge(box, resource);
    }
    alpha = (f32)fn_802623AC(150.0f * (box->alpha_178 / 255.0f));
    return alpha;
}

/*
 * status_window_draw_layout: lay out and draw a status window.
 * Game: the battle target box and the ship battle tags: a name, numbers, item icons
 *   and a gauge in a framed box.
 * In: window; resource, its texture list; layout, 1 to 10.
 * Out: nothing.
 * Side effects: draws the window and spawns its icon effects, as above. With
 *   --widescreen it remembers the edge pin it was drawn under, for the window's
 *   effects (skies_widescreen_pin_remember; port only, off by default).
 * Confirmed: the opening replay's first battle and the s35 replay's ship battles at
 *   4:3, 16:9 and 21:9; docs/widescreen.md "Edge pinning".
 */
void status_window_draw_layout(StatusWindow *window, void *resource, int layout_wide)
{
    s16 layout = (s16)layout_wide; /* skies: narrowed on entry, as on PowerPC */
    skies_widescreen_pin_remember(window); /* skies: --widescreen, for the window's effects */
    s8 count;
    s16 text_length;
    s8 length;
    WindowBox *box;
    char *text;
    u32 colors[4];
    s32 grid_y;
    s16 left;
    s16 y1;
    s16 grid_right;
    s32 y;
    s32 pos;
    s32 cell;
    s16 right;
    u8 alpha;
    s16 bottom;
    s32 slot;
    s32 blink;
    s16 text_x = 0;
    s16 item_x = 0;
    s16 x;
    s32 i;
    s32 j;

    if (resource == 0) {
        return;
    }
    box = &window->box_78;
    text = box->text_00;
    alpha = status_window_draw_layout_part2(window, box, resource);
    x = box->x_10;
    y = box->y_14;

    switch (layout) {
    case 1:
    case 2:
        left = x + 0x60;
        y1 = y;
        if (window->mode_4A == 0) {
            window->blink_202++;
            if (window->blink_202 > 39) {
                window->blink_202 = 0;
            }
            status_window_choose_blink_colours(colors, window->icon_10, window->blink_202, alpha);
            status_window_draw_gradient_rect(x, y - 16, left, y1, colors, -1.12f);
        } else {
            status_window_draw_flat_rect(x, y - 16, left, y1, alpha << 24, -1.12f);
        }
        status_window_draw_number_strip(x, y - 16, HOST(box->font_20), box->index_174, 0, box->alpha_178, -1.11f);
        break;
    case 3:
    case 6:
    case 8:
    case 10:
        if (fn_8025EF88(text, "") != 0) {
            x += 0x30 - strlen(text) * 6;
            strlen(text);
            box->text_x_18 = x;
            box->text_y_1C = (s16)(y - 16);
            if (window->flags_00 & 0x800000) {
                text_length = strlen(text);
                status_window_spawn_digit_tasks(window, resource, fn_8025F1F4(text), text_length, box->style_176, box->depth_170);
                window->flags_00 &= 0xFF7FFFFF;
                window->timer_42 = 60;
            } else if (!(window->flags_00 & 0x400000)) {
                text_length = strlen(text);
                status_window_draw_number(resource, -2.02 - 0.01 * window->icon_10, x, y - 16, fn_8025F1F4(text), text_length, box->style_176, box->alpha_178);
            }
            window->timer_42--;
            if (window->timer_42 <= 0) {
                window->flags_00 &= 0xFF7FFFFF;
                window->flags_00 &= 0xFFBFFFFF;
            }
            if (layout == 10) {
                status_window_draw_ui_quad(box->depth_170, x - 25, y - 16, 0, resource, 0, box->alpha_178);
                status_window_draw_ui_quad(box->depth_170, x + strlen(text) * 13 + 1, y - 16, 1, resource, 0,
                            box->alpha_178);
            }
        } else {
            left = x + 0x60;
            y1 = y;
            if (window->flags_00 & 0x800000) {
                window->flags_00 &= 0xFF7FFFFF;
            }
            if (window->mode_4A == 0) {
                window->blink_202++;
            if (window->blink_202 > 39) {
                    window->blink_202 = 0;
                }
                status_window_choose_blink_colours(colors, window->icon_10, window->blink_202, alpha);
                status_window_draw_gradient_rect(x, y - 16, left, y1, colors, box->depth_170 - 0.21);
            } else {
                status_window_draw_flat_rect(x, y - 16, left, y1, alpha << 24, box->depth_170 - 0.21);
            }
            status_window_draw_number_strip(x, y - 16, HOST(box->font_20), box->index_174, 0, box->alpha_178, box->depth_170);
        }
        break;
    case 4:
        i = 0;
        count = 0;
        while (box->items_24[i].id_1A >= 0) {
            count++;
            if (++i >= 3) {
                break;
            }
        }
        length = strlen(text);
        switch (count) {
        case 0:
            text_x = x + 0x30 - length * 6;
            break;
        case 1:
            item_x = x + 0x3C;
            text_x = x + 0x18 - length * 6;
            break;
        case 2:
            item_x = x + 0x30;
            text_x = x + 0x18 - length * 6;
            break;
        case 3:
            if (length <= 2) {
                item_x = x + 0x18;
            } else {
                item_x = x + 0x24;
            }
            text_x = x + 0x0C - length * 6;
            break;
        }
        bottom = y;
        blink = 0;
        if (window->flags_00 & 0x20000000) {
            for (i = 0; i < 3; i++) {
                if (box->items_24[i].id_1A >= 0) {
                    blink = 1;
                    window->timer_42 = 60;
                    break;
                }
            }
            window->flags_00 &= 0xDFFFFFFF;
        } else if (window->timer_42--, window->timer_42 <= 0) {
            window->flags_00 &= 0xDFFFFFFF;
            window->flags_00 &= 0xEFFFFFFF;
        }
        for (slot = 0; slot < count; slot++) {
            if (box->items_24[slot].id_1A >= 0) {
                s32 edge = item_x + slot * 0x18;

                left = edge;
                right = (s16)edge + 0x18;

                box->items_24[slot].x_04 = left;
                box->items_24[slot].y_08 = (s16)(y - 24);
                box->items_24[slot].color_00 = status_window_draw_layout_item_color(box, &box->items_24[slot]);
                if (blink == 1) {
                    status_window_draw_layout_init_icon(task_create_after_parent(window->owner_1F8, window_effect_task_by_index(0)), window, resource, box->depth_170, box->items_24[slot].id_1A, 0, slot);
                } else if (!(window->flags_00 & 0x10000000)) {
                    status_window_draw_item_icon(left, y - 24, right, bottom, resource, box->depth_170, &box->items_24[slot], 0);
                }
            }
        }
        pos = box->y_14 - 16.0f;
        if (fn_8025EF88(text, "") != 0) {
            box->text_x_18 = text_x;
            box->text_y_1C = (s16)pos;
            if (window->flags_00 & 0x800000) {
                text_length = strlen(text);
                status_window_spawn_digit_tasks(window, resource, fn_8025F1F4(text), text_length, box->style_176, box->depth_170);
                window->flags_00 &= 0xFF7FFFFF;
                window->timer_42 = 60;
            } else if (!(window->flags_00 & 0x400000)) {
                text_length = strlen(text);
                status_window_draw_number(resource, -2.02 - 0.01 * window->icon_10, text_x, pos, fn_8025F1F4(text), text_length, box->style_176, box->alpha_178);
            }
            window->timer_42--;
            if (window->timer_42 <= 0) {
                window->flags_00 &= 0xFF7FFFFF;
                window->flags_00 &= 0xFFBFFFFF;
            }
        } else {
            window->flags_00 &= 0xFF7FFFFF;
        }
        break;
    case 5:
    case 9:
        /* This row reuses the scratch locals of the other layouts: `bottom` is the
         * row's running left edge, `right` its bottom edge, `y1` a cell's right edge,
         * `i` the "new icons" flag once the count is consumed, and `pos` the slot. */
        i = 1;
        while (box->items_24[i].id_1A >= 0) {
            if (++i >= 3) {
                break;
            }
        }
        bottom = x + (0x30 - i * 12);
        right = y;
        i = 0;
        if (layout == 5) {
            if (window->flags_00 & 0x20000000) {
                for (j = 0; j < 3; j++) {
                    if (box->items_24[j].id_1A >= 0) {
                        i = 1;
                        window->timer_42 = 60;
                        break;
                    }
                }
                window->flags_00 &= 0xDFFFFFFF;
            } else if (window->timer_42--, window->timer_42 <= 0) {
                window->flags_00 &= 0xDFFFFFFF;
                window->flags_00 &= 0xEFFFFFFF;
            }
        }
        for (pos = 0; pos < 3; pos++) {
            if (box->items_24[pos].id_1A >= 0) {
                s32 edge = bottom + pos * 0x18;

                left = edge;
                y1 = (s16)edge + 0x18;

                box->items_24[pos].x_04 = left;
                box->items_24[pos].y_08 = (s16)(y - 24);
                box->items_24[pos].color_00 = status_window_draw_layout_item_color(box, &box->items_24[pos]);
                if (layout == 9) {
                    if (window->flags_00 & 0x2000000) {
                        status_window_draw_layout_init_icon(task_create_after_parent(window->owner_1F8, window_effect_task_by_index(2)), window, resource, box->depth_170, box->items_24[pos].id_1A, 0, pos);
                        window->flags_00 &= 0xFDFFFFFF;
                        window->timer_42 = 60;
                    } else if (!(window->flags_00 & 0x1000000)) {
                        status_window_draw_item_icon(left, y - 24, y1, right, resource, box->depth_170, &box->items_24[pos], 0);
                    }
                    window->timer_42--;
                    if (window->timer_42 <= 0) {
                        window->flags_00 &= 0xFDFFFFFF;
                        window->flags_00 &= 0xFEFFFFFF;
                    }
                } else if (i == 1) {
                    status_window_draw_layout_init_icon(task_create_after_parent(window->owner_1F8, window_effect_task_by_index(0)), window, resource, box->depth_170, box->items_24[pos].id_1A, 0, pos);
                    window->flags_00 &= 0xDFFFFFFF;
                    window->timer_42 = 60;
                } else if (!(window->flags_00 & 0x10000000)) {
                    status_window_draw_item_icon(left, y - 24, y1, right, resource, box->depth_170, &box->items_24[pos], 0);
                }
            }
        }
        break;
    }

    switch (layout) {
    case 1:
    case 2:
    case 6:
    case 8:
        blink = 0;
        if (window->flags_00 & 0x8000000) {
            for (i = 0; i < 8; i++) {
                if (box->items_24[i].id_1A >= 0 && box->items_24[i].type_1E == 2) {
                    blink = 1;
                    window->timer_42 = 120;
                    break;
                }
            }
            window->flags_00 &= 0xF7FFFFFF;
        } else if (window->timer_42--, window->timer_42 <= 0) {
            window->flags_00 &= 0xF7FFFFFF;
            window->flags_00 &= 0xFBFFFFFF;
        }
        for (cell = 0; cell < 8; cell++) {
            if (box->items_24[cell].id_1A >= 0) {
                pos = box->x_10 + (f32)((cell % 4) * 0x18);
                grid_y = 8.0f + box->y_14 + (f32)((cell / 4) * 0x18);
                grid_right = pos + 0x18;
                y1 = grid_y + 0x18;

                box->items_24[cell].x_04 = (s16)pos;
                box->items_24[cell].y_08 = (s16)grid_y;
                box->items_24[cell].color_00 = status_window_draw_layout_item_color(box, &box->items_24[cell]);
                if (box->items_24[cell].type_1E != 2) {
                    status_window_draw_item_icon(pos, grid_y, grid_right, y1, resource, box->depth_170 - 2.0f,
                                &box->items_24[cell], 0);
                } else if (blink == 1) {
                    window->flags_00 |= 0x4000000u;
                    for (i = 0; i < 24; i++) {
                        status_window_draw_layout_init_icon(task_set_task(task_layer4, window_effect_task_by_index(1)), window, resource,
                                              box->depth_170, box->items_24[cell].id_1A, i, cell);
                    }
                }
            }
        }
        break;
    }
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8021D648: draw an indexed UI quad --- */

/*
 * Override for src/matching/fn_8021D648.c (draw an indexed UI quad): the texture list
 * it takes keeps its retail layout {entries, count} (model_data.h; the list
 * battle_member_find_secondary_texture or the battle's status_window_textures names, as texture_cache_register_list, battle_texture_find_by_prefix and
 * render_texture_select_list read it), so its entries word is a guest address and the count is at
 * +0x04; the decomp's `void *` moved the count to host +0x08. This unit only reads the
 * count and hands the list on (render_texture_select_list, status_window_find_texture_by_prefix).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void status_window_draw_ui_quad(f32 depth, int x_wide, int y_wide, int alternate_wide,
                 TextureList *resource, int index, int alpha_wide)
{
    /* skies: narrowed on entry, as on PowerPC */
    s16 x = (s16)x_wide;
    s16 y = (s16)y_wide;
    s16 alternate = (s16)alternate_wide;
    u8 alpha = (u8)alpha_wide;
    DrawContext context;
    TexturedVertex vertices[4];
    f32 u0;
    f32 v0;
    s16 width;
    s16 height;
    u32 color;

    draw_context_init_default(&context);
    if (draw_context_push(&context) != 0) {
        render_texture_select_list(resource);
        {
            s16 resource_index = (s16)status_window_find_texture_by_prefix(resource, (const signed char *)texture_name_prefixes[1]);
            u32 count = resource->count_04;
            if (count <= (u16)resource_index) {
                resource_index = (s16)(count - 1);
            }
            render_texture_bind_current_list((s16)resource_index);
        }

        if (index != 0) {
            context.blend_source = 8;
            context.blend_destination = 10;
        }

        if (alternate == 0) {
            u0 = 0.454902f;
            height = 24;
            v0 = 0.75294125f;
            width = 16;
            y += 2;
        } else {
            v0 = 0.53333336f;
            height = 21;
            u0 = 0.5019608f;
            width = 13;
            y += 5;
        }

        color = ((u32)alpha << 24) | 0x0014DCFA;
        depth = screen_depth_map_range(depth - 2.0f);

        vertices[0].x = (f32)x;
        vertices[0].y = (f32)y;
        vertices[0].u = u0;
        vertices[0].v = v0;
        vertices[0].z = depth;
        vertices[0].color = color;

        vertices[1].x = (f32)x;
        vertices[1].y = (f32)(y + width);
        vertices[1].u = u0;
        vertices[1].v = (f32)(width * 4) * 0.003921569f + v0;
        vertices[1].z = depth;
        vertices[1].color = color;

        vertices[2].x = (f32)(x + height);
        vertices[2].y = (f32)y;
        vertices[2].u = (f32)(height * 4) * 0.003921569f + u0;
        vertices[2].v = v0;
        vertices[2].z = depth;
        vertices[2].color = color;

        vertices[3].x = (f32)(x + height);
        vertices[3].y = (f32)(y + width);
        vertices[3].u = (f32)(height * 4) * 0.003921569f + u0;
        vertices[3].v = (f32)(width * 4) * 0.003921569f + v0;
        vertices[3].z = depth;
        vertices[3].color = color;

        primitive_textured_strip_2d(vertices, 4, 1);
        draw_context_pop(0);
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x8021D8D8: draw a number with the digit sprite font --- */

/*
 * Override for src/matching/fn_8021D8D8.c (draw a number with a digit sprite font):
 * the texture list it takes keeps its retail layout {entries, count} (model_data.h;
 * the list battle_member_find_secondary_texture or the battle's status_window_textures names, as texture_cache_register_list, battle_texture_find_by_prefix
 * and render_texture_select_list read it), so its entries word is a guest address and the count is at
 * +0x04; the decomp's `void *` moved the count to host +0x08. This unit only reads the
 * count and hands the list on (render_texture_select_list, status_window_find_texture_by_prefix).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void status_window_draw_number(TextureList *resource, f32 depth, int x_wide,
                 int y_wide, int value, int digits_wide, int palette_wide, int alpha_wide)
{
    /* skies: narrowed on entry, as on PowerPC */
    s16 x = (s16)x_wide;
    s16 y = (s16)y_wide;
    s16 digits = (s16)digits_wide;
    s16 palette = (s16)palette_wide;
    u8 alpha = (u8)alpha_wide;
    DrawContext context;
    TexturedVertex vertices[4];
    u32 colors[4];
    int i;
    s16 exponent;
    int divisor;
    int digit;
    int row;
    int column;
    int j;
    int quotient;
    int vertex;
    f32 u0;
    f32 v0;
    f32 x0;
    f32 y0;
    f32 x1;
    f32 y1;
    u32 color;

    colors[0] = status_number_colors[0];
    colors[1] = status_number_colors[1];
    colors[2] = status_number_colors[2];
    colors[3] = status_number_colors[3];
    divisor = 1;
    draw_context_init_default(&context);
    if (draw_context_push(&context) != 0) {
        render_texture_select_list(resource);
        {
            s16 resource_index = (s16)status_window_find_texture_by_prefix(resource, (const signed char *)texture_name_prefixes[1]);
            u32 count = resource->count_04;
            if (count <= (u16)resource_index) {
                resource_index = (s16)(count - 1);
            }
            render_texture_bind_current_list((s16)resource_index);
        }

        color = (u32)alpha << 24;
        if (palette >= 1 && palette <= 3) {
            color |= colors[palette];
        } else {
            color |= colors[0];
        }
        depth = screen_depth_map_range(depth);

        exponent = digits - 1;
        for (i = 0; i < digits; i++, divisor = 1) {
            for (j = 0; j < exponent; j++) {
                divisor *= 10;
            }
            quotient = value / divisor;
            digit = (s16)quotient;
            row = digit / 4;
            column = digit % 4;

            u0 = (f32)(column * 0x38) * (1.0f / 255.0f);
            v0 = (f32)(row * 0x44) * (1.0f / 255.0f);
            x0 = (f32)(x + i * 13);
            y0 = (f32)y;

            x1 = 13.0f + x0;
            y1 = 16.0f + y0;
            value -= quotient * divisor;
            for (vertex = 0; vertex < 4; vertex++) {
                if (vertex < 2) {
                    vertices[vertex].x = x0;
                    vertices[vertex].u = u0;
                } else {
                    vertices[vertex].x = x1;
                    vertices[vertex].u = 0.20392159f + u0;
                }
                if (vertex % 2 != 0) {
                    vertices[vertex].y = y1;
                    vertices[vertex].v = 0.2509804f + v0;
                } else {
                    vertices[vertex].y = y0;
                    vertices[vertex].v = v0;
                }
                vertices[vertex].z = depth;
                vertices[vertex].color = color;
            }

            primitive_textured_strip_2d(vertices, 4, 1);
            exponent--;
        }
        draw_context_pop(0);
    }
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x8021DC68: draw a window's gauge --- */

/*
 * Override for src/matching/fn_8021DC68.c (draw a gauge window): the texture list it
 * takes keeps its retail layout {entries, count} (model_data.h; the list battle_member_find_secondary_texture
 * or the battle's status_window_textures names, as texture_cache_register_list, battle_texture_find_by_prefix and render_texture_select_list read
 * it), so its entries word is a guest address and the count is at +0x04; the decomp's
 * `void *` moved the count to host +0x08. This unit only reads the count and hands the
 * list on (render_texture_select_list, status_window_find_texture_by_prefix).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
void status_window_draw_gauge(WindowBox *box, TextureList *resource)
{
    DrawContext context;
    TexturedVertex vertices[4];
    u32 bar_color;
    s16 bar_x;
    s16 bar_y;
    s16 cover_y;
    s16 cover_x;
    int cover_bottom;
    TexturedVertex *cover_vertex;
    int cover_i;

    draw_context_init_default(&context);
    render_texture_select_list(resource);
    {
        s16 resource_index = (s16)status_window_find_texture_by_prefix(resource, (const signed char *)texture_name_prefixes[0]);
        u32 count = resource->count_04;
        if (count <= (u16)resource_index) {
            resource_index = (s16)(count - 1);
        }
        render_texture_bind_current_list((s16)resource_index);
    }

    /* Frame. */
    {
        u32 color;
        s16 x;
        s16 y;
        int right;
        int bottom;
        f32 depth;
        int i;
        TexturedVertex *vertex;

        x = (s16)box->x_10;
        y = (s16)box->y_14;
        color = ((u32)(int)(f32)fn_802623AC((f32)box->alpha_178 / 255.0f * 200.0f) << 24) |
                0x00C8C8C8;
        depth = screen_depth_map_range(box->depth_170 - 2.02f);
        right = x + 96;
        bottom = y + 8;
        for (i = 0, vertex = vertices; i < 4; i++, vertex++) {
            if (i < 2) {
                vertex->x = (f32)x;
                vertex->u = 0.09019608f;
            } else {
                vertex->x = (f32)right;
                vertex->u = 0.15294118f;
            }
            if (i % 2) {
                vertex->y = (f32)bottom;
                vertex->v = 0.654902f;
            } else {
                vertex->y = (f32)y;
                vertex->v = 0.09019608f;
            }
            vertex->z = depth;
            vertex->color = color;
        }
        if (draw_context_push(&context) != 0) {
            primitive_textured_strip_2d(vertices, 4, 1);
            draw_context_pop(0);
        }
    }

    /* Fill bar. */
    draw_context_init_default(&context);
    {
        s16 bar_right;
        u32 alpha;
        f32 depth;
        f32 fill;
        f32 phase;
        f32 green;
        TexturedVertex *vertex;
        int i;

        fill = box->fill_16C;
        bar_x = (s16)(16.0f + box->x_10);
        bar_y = (s16)box->y_14;
        bar_right = bar_x + (int)(f32)fn_802623AC(80.0f * fill);
        if (fill > 0.0f && bar_right == bar_x) {
            bar_right = bar_x + 1;
        }
        alpha = (int)(f32)fn_802623AC((f32)box->alpha_178 / 255.0f * 255.0f);
        if (fill > 0.5f) {
            phase = 2.0f * (1.0f - fill);
            fill = 32.0f + (f32)fn_802623AC(188.0f * phase);
            green = 250.0f - (f32)fn_802623AC(50.0f * phase);
        } else {
            phase = 1.0f - 2.0f * fill;
            fill = 220.0f + (f32)fn_802623AC(10.0f * phase);
            green = 200.0f - (f32)fn_802623AC(168.0f * phase);
        }
        bar_color = (alpha << 24) | ((u32)(u8)(int)fill << 16) | ((u32)(u8)(int)green << 8) | 0x20;
        depth = screen_depth_map_range(box->depth_170 - 2.01f);
        for (i = 0, vertex = vertices; i < 4; i++, vertex++) {
            if (i < 2) {
                vertex->x = (f32)bar_x;
                vertex->u = 0.4039216f;
            } else {
                vertex->x = (f32)bar_right;
                vertex->u = 0.43529415f;
            }
            if (i % 2) {
                vertex->y = (f32)(bar_y + 5);
                vertex->v = 0.56078434f;
            } else {
                vertex->y = (f32)bar_y;
                vertex->v = 0.5294118f;
            }
            vertex->z = depth;
            vertex->color = bar_color;
        }
        context.blend_source = 8;
        context.blend_destination = 10;
        if (draw_context_push(&context) != 0) {
            primitive_textured_strip_2d(vertices, 4, 1);
            draw_context_pop(0);
        }
    }

    /* Cover and markers. */
    draw_context_init_default(&context);
    if (draw_context_push(&context) != 0) {
        {
            f32 right;

            cover_x = (s16)box->x_10;
            cover_y = (s16)box->y_14;
            right = 16.0f + (f32)cover_x;
            cover_bottom = cover_y + 8;
            for (cover_i = 0, cover_vertex = vertices; cover_i < 4; cover_i++, cover_vertex++) {
                if (cover_i < 2) {
                    cover_vertex->x = (f32)cover_x;
                    cover_vertex->u = 0.0f;
                } else {
                    cover_vertex->x = right;
                    cover_vertex->u = 0.49803925f;
                }
                if (cover_i % 2) {
                    cover_vertex->y = (f32)cover_bottom;
                    cover_vertex->v = 0.24705884f;
                } else {
                    cover_vertex->y = (f32)cover_y;
                    cover_vertex->v = 0.0f;
                }
                cover_vertex->z = screen_depth_map_range(box->depth_170 - 2.0f);
                cover_vertex->color = ((u32)box->alpha_178 << 24) | 0x00FFFFFF;
            }
            primitive_textured_strip_2d(vertices, 4, 1);
        }
        {
            s16 x;
            s16 y;

            x = (s16)(16.0f + box->x_10);
            y = (s16)(5.0f + box->y_14);
            vertices[0].x = (f32)x;
            vertices[0].y = (f32)y;
            vertices[0].u = 0.49803925f;
            vertices[0].v = 0.18431373f;
            vertices[0].z = screen_depth_map_range(box->depth_170 - 1.99f);
            vertices[1].x = (f32)x;
            vertices[1].y = (f32)(y + 3);
            vertices[1].u = vertices[0].u;
            vertices[1].v = 0.24705884f;
            vertices[1].z = screen_depth_map_range(box->depth_170 - 1.99f);
            vertices[2].x = (f32)(x + 3);
            vertices[2].y = (f32)y;
            vertices[2].u = 0.56078434f;
            vertices[2].v = vertices[0].v;
            vertices[2].z = screen_depth_map_range(box->depth_170 - 1.99f);
            vertices[3].x = vertices[2].x;
            vertices[3].y = vertices[1].y;
            vertices[3].u = vertices[2].u;
            vertices[3].v = vertices[1].u;
            vertices[3].z = screen_depth_map_range(box->depth_170 - 1.99f);
            primitive_textured_strip_2d(vertices, 4, 1);
        }
        {
            s16 x;
            s16 y;

            x = (s16)(19.0f + box->x_10);
            y = (s16)(5.0f + box->y_14);
            vertices[0].x = (f32)x;
            vertices[0].y = (f32)y;
            vertices[0].u = 0.5921569f;
            vertices[0].v = 0.18431373f;
            vertices[0].z = screen_depth_map_range(box->depth_170 - 1.98f);
            vertices[1].x = vertices[0].x;
            vertices[1].y = (f32)(y + 3);
            vertices[1].u = vertices[0].u;
            vertices[1].z = screen_depth_map_range(box->depth_170 - 1.98f);
            vertices[2].x = (f32)(x + 69);
            vertices[2].y = vertices[0].y;
            vertices[2].u = 0.7176471f;
            vertices[2].v = vertices[0].u;
            vertices[2].z = screen_depth_map_range(box->depth_170 - 1.98f);
            vertices[3].x = vertices[2].x;
            vertices[3].y = vertices[1].y;
            vertices[3].u = vertices[2].u;
            vertices[3].v = vertices[1].v;
            vertices[3].z = screen_depth_map_range(box->depth_170 - 1.98f);
            primitive_textured_strip_2d(vertices, 4, 1);
        }
        {
            s16 x;
            s16 y;

            x = (s16)(88.0f + box->x_10);
            y = (s16)(5.0f + box->y_14);
            vertices[0].x = (f32)x;
            vertices[0].y = (f32)y;
            vertices[0].u = 0.7490196f;
            vertices[0].v = 0.18431373f;
            vertices[0].z = screen_depth_map_range(box->depth_170 - 1.97f);
            vertices[1].x = vertices[0].x;
            vertices[1].y = (f32)(y + 3);
            vertices[1].u = vertices[0].u;
            vertices[1].v = 0.24705884f;
            vertices[1].z = screen_depth_map_range(box->depth_170 - 1.97f);
            vertices[2].x = (f32)(x + 8);
            vertices[2].y = vertices[0].y;
            vertices[2].u = 1.0f;
            vertices[2].v = vertices[0].v;
            vertices[2].z = screen_depth_map_range(box->depth_170 - 1.97f);
            vertices[3].x = vertices[2].x;
            vertices[3].y = vertices[1].y;
            vertices[3].u = vertices[2].u;
            vertices[3].v = vertices[1].v;
            vertices[3].z = screen_depth_map_range(box->depth_170 - 1.97f);
            primitive_textured_strip_2d(vertices, 4, 1);
        }
    }
    draw_context_pop(0);
}
#pragma STDC FP_CONTRACT DEFAULT /* retail: #pragma fp_contract reset (decision 0013) */

/* --- 0x8021E75C: draw an item's icon --- */

/*
 * Override for src/matching/fn_8021E75C.c (draw an item icon packet): the texture list
 * it takes keeps its retail layout {entries, count} (model_data.h; the list
 * battle_member_find_secondary_texture or the battle's status_window_textures names, as texture_cache_register_list, battle_texture_find_by_prefix and
 * render_texture_select_list read it), so its entries word is a guest address and the count is at
 * +0x04; the decomp's `void *` moved the count to host +0x08. This unit only reads the
 * count and hands the list on (render_texture_select_list, status_window_find_texture_by_prefix).
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void status_window_draw_item_icon(int x0_wide, int y0_wide, int x1_wide, int y1_wide,
                 TextureList *resource, f32 depth,
                 WindowItem *item, int alternate)
{
    /* skies: narrowed on entry, as on PowerPC */
    s16 x0 = (s16)x0_wide;
    s16 y0 = (s16)y0_wide;
    s16 x1 = (s16)x1_wide;
    s16 y1 = (s16)y1_wide;
    DrawContext context;
    char name[0x10];
    TexturedVertex packets[4];
    int i;

    draw_context_init_default(&context);
    if (alternate != 0) {
        context.blend_source = 8;
        context.blend_destination = 10;
    }

    fn_8025CB24(name, status_window_draw_item_icon_format, item->id_1A);
    render_texture_select_list(resource);
    {
        s16 index = status_window_find_texture_by_prefix(resource, (const signed char *)name);
        u32 count = resource->count_04;
        if (count <= (u16)index) {
            index = count - 1;
        }
        render_texture_bind_current_list((s16)index);
    }
    depth = screen_depth_map_range(depth);

    for (i = 0; i < 4; i++) {
        if (i < 2) {
            packets[i].x = (f32)x0;
            packets[i].u = 0.0f;
        } else {
            packets[i].x = (f32)x1;
            packets[i].u = 1.0f;
        }
        if (i % 2) {
            packets[i].y = (f32)y1;
            packets[i].v = 1.0f;
        } else {
            packets[i].y = (f32)y0;
            packets[i].v = 0.0f;
        }
        packets[i].z = depth;
        packets[i].color = item->color_00;
    }

    if (draw_context_push(&context) != 0) {
        primitive_textured_strip_2d(packets, 4, 1);
        draw_context_pop(0);
    }
}

/* --- 0x8021E94C: blend the four blink colours by the blink count --- */

void status_window_blend_blink_colours(u32 *colors, int value_wide, u32 alpha)
{ s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    ColorRGB *to;
    ColorRGB *from;
    s32 from0;
    s32 from1;
    s32 from2;
    ColorRGB palette[4] = {{{0, 255, 0}}, {{255, 255, 0}}, {{0, 100, 255}}, {{255, 0, 255}}};
    ColorStep pairs[4];
    s16 delta[3];
    u8 rgb[3];
    s16 fraction;
    s16 next;
    s16 current;
    s16 after;
    s16 last;
    s32 i;
    ColorStep *pair;
    s32 step0;
    s32 step1;
    s16 *d;
    u8 *out;

    next = (value + 10) / 10 % 4;
    current = value / 10;
    after = (value + 20) / 10 % 4;
    last = (value + 30) / 10 % 4;
    pairs[0].to = next;
    pairs[0].from = current;
    pairs[1].to = after;
    pairs[1].from = next;
    pairs[2].to = last;
    pairs[2].from = after;
    pairs[3].to = current;
    pairs[3].from = last;
    fraction = value % 10;

    d = delta;
    out = rgb;
    pair = pairs;
    for (i = 0; i < 4; i++) {
        from = palette;
        step0 = pair->to;
        to = from;
        step1 = pair->from;
        pair++;
        from += step1;
        to += step0;

        from0 = from->channel[0];
        from1 = from->channel[1];
        from2 = from->channel[2];
        d[0] = (to->channel[0] - from0) / 10;
        d[1] = (to->channel[1] - from1) / 10;
        d[2] = (to->channel[2] - from2) / 10;
        out[0] = from0 + fraction * d[0];
        out[1] = from1 + fraction * d[1];
        out[2] = from2 + fraction * d[2];
        colors[i] = alpha << 24 | out[0] << 16 | out[1] << 8 | out[2];
    }
}

/* --- 0x8021EB44: choose a window's blink colours from its record's flags --- */

void status_window_choose_blink_colours(u32 *colors, int index_wide, int value_wide, u32 alpha)
{ s16 index = (s16)index_wide; s16 value = (s16)value_wide; /* skies: narrowed on entry, as on PowerPC */
    BlinkRecord *record;
    u32 values[5];
    u32 mask;
    s16 count;
    int i;

    count = 0;
    record = battle_members[index];
    if ((record->flags_1C & 0x10) != 0) {
        status_window_blend_blink_colours(colors, value, alpha);
        return;
    }

    values[0] = 0;
    if ((record->flags_1C & 0x4) != 0) {
        count++;
        values[count] = 0x0000FF00;
    }
    if ((record->flags_1C & 0x8) != 0) {
        count++;
        values[count] = 0x00FFFF00;
    }
    if ((record->flags_1C & 0x40) != 0) {
        count++;
        values[count] = 0x000064FF;
    }
    if ((record->flags_1C & 0x1) != 0) {
        count++;
        values[count] = 0x00FF00FF;
    }

    mask = alpha << 24;
    for (i = 0; i <= count; i++) {
        values[i] |= mask;
    }

    if (count == 1) {
        colors[0] = values[1];
        colors[1] = values[1];
        colors[2] = values[1];
        colors[3] = values[1];
    } else if (count == 2) {
        colors[0] = values[1];
        colors[1] = values[1];
        colors[2] = values[2];
        colors[3] = values[2];
    } else if (count == 3) {
        colors[0] = values[1];
        colors[1] = values[2];
        colors[2] = values[3];
        colors[3] = values[0];
    } else if (count == 4) {
        colors[0] = values[1];
        colors[1] = values[2];
        colors[2] = values[3];
        colors[3] = values[4];
    } else {
        colors[0] = values[0];
        colors[1] = values[0];
        colors[2] = values[0];
        colors[3] = values[0];
    }
}

/* --- 0x8021EDE0: select a texture by clamped index --- */

/*
 * Override for src/matching/fn_8021EDE0.c (select a texture by clamped index): the
 * texture list keeps its retail 8-byte layout {entries, count} (sprite_quads.h's
 * SpriteQuadList, status_window_find_texture_by_prefix); its callers pass HOST(payload->resource_74) or
 * ship_gauge_textures (ship_gauge_window_draw_portraits). The decomp declares the entries word a pointer, which
 * on the host moves the count to +0x08, past the list, so the index would be clamped
 * to whatever follows it. The entries word is a guest address here (guest.h); this
 * unit reads only the count.
 * Port rule: preserve retail ABI and data assumptions; Decision 0008.
 *
 * Clamps the index (compared as an unsigned 16-bit value) to the list's last entry,
 * count - 1, and selects that entry with render_texture_bind_current_list.
 */

void status_window_select_texture(TextureList* table, int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    if (table->count_04 <= (u16)index) {
        index = table->count_04 - 1;
    }
    render_texture_bind_current_list(index);
}

/* --- 0x8021EE1C: find a texture by name prefix --- */

/*
 * Override for src/matching/fn_8021EE1C.c (find a texture by name prefix): the texture
 * list keeps its retail layout (model_data.h, "NJTL"): {entries, count} with 12-byte
 * entries {name, attributes, texture}, whose entries and name words are guest
 * addresses after the relocation; the decomp's pointers made the entries 0x10 bytes and
 * moved the count to host +0x08.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008.
 *
 * Returns -1 for a null list, entries or count; otherwise the index of the first entry
 * whose name starts with `name`, or -1.
 */

int status_window_find_texture_by_prefix(TextureList *table, const signed char *name)
{
    short character_index;
    short name_length;
    unsigned int entry_index;
    TextureName *entries;

    if (table == 0 || table->names_00 == 0 || table->count_04 == 0) {
        return -1;
    }
    entries = HOST(table->names_00);
    name_length = strlen((const char *)name);
    for (entry_index = 0; entry_index < table->count_04; entry_index++) {
        const signed char *entry_name;

        character_index = 0;
        entry_name = HOST(entries[entry_index].name_00);
        while (character_index < name_length) {
            if (entry_name[character_index] != name[character_index]) {
                break;
            }
            character_index++;
        }
        if (character_index == name_length) {
            return entry_index;
        }
    }
    return -1;
}

/* --- 0x8021EEF4: set a draw context's alpha and a tint by kind --- */

void status_window_set_alpha_and_tint(DrawContext *context, int mode_wide, float input)
{ s16 mode = (s16)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    context->alpha = input;

    switch (mode) {
    case 1:
        context->red = 0.9019608f;
        context->green = 0.1254902f;
        context->blue = 0.1254902f;
        break;
    case 2:
        context->red = 0.1254902f;
        context->green = 0.98039216f;
        context->blue = 0.1254902f;
        break;
    case 3:
        context->red = 0.078431375f;
        context->green = 0.8627451f;
        context->blue = 0.98039216f;
        break;
    default:
        context->red = 1.0f;
        context->green = 1.0f;
        context->blue = 1.0f;
        break;
    }
}

/* --- 0x8021EF80: set an effect's sprite frame from a size, an atlas rectangle and a pivot --- */

/*
 * Override for src/matching/fn_8021EF80.c (set an effect's sprite frame from a size,
 * an atlas rectangle and a pivot mode): the effect payload is the host WindowEffect
 * (window_effect.h), so its sprite record is sprite_draw_record's host SpriteRecord and the
 * frame record follows it at host +0x40. The record's texture list and frame table are
 * host pointers; retail stored the frame's address through a 32-bit word (+0x28),
 * which the decomp kept as `(u32)&state->value_2C`, cutting the host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0010 (private payloads).
 *
 * Copies the size to the frame, sets the pivot (half sizes) by mode: 0 and default
 * centre, 1 top left, 2 top right, 3 bottom left, 4 bottom right, 5 top centre, 6
 * bottom centre, 7 left centre, 8 right centre; then the atlas rectangle, the texture
 * key (the payload's texture index) and a zero pad, and points the sprite record at
 * the payload's texture list and at the frame.
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

void window_effect_set_sprite_frame(WindowEffect *state, const EffectPair *pair,
                 const EffectQuad *quad, int mode_wide)
{
    s16 mode = (s16)mode_wide; /* skies: narrowed on entry, as on PowerPC */
    SpriteFrame *frame = &state->frame_40;

    frame->w_00 = pair->first;
    frame->h_02 = pair->second;

    switch (mode) {
    case 0:
    default:
        frame->half_w_04 = pair->first / 2;
        frame->half_h_06 = pair->second / 2;
        break;
    case 1:
        frame->half_w_04 = 0;
        frame->half_h_06 = 0;
        break;
    case 2:
        frame->half_w_04 = pair->first;
        frame->half_h_06 = 0;
        break;
    case 3:
        frame->half_w_04 = 0;
        frame->half_h_06 = pair->second;
        break;
    case 4:
        frame->half_w_04 = pair->first;
        frame->half_h_06 = pair->second;
        break;
    case 5:
        frame->half_w_04 = pair->first / 2;
        frame->half_h_06 = 0;
        break;
    case 6:
        frame->half_w_04 = pair->first / 2;
        frame->half_h_06 = pair->second;
        break;
    case 7:
        frame->half_w_04 = 0;
        frame->half_h_06 = pair->second / 2;
        break;
    case 8:
        frame->half_w_04 = pair->first;
        frame->half_h_06 = pair->second / 2;
        break;
    }

    frame->u0_08 = quad->first;
    frame->v0_0A = quad->second;
    frame->u1_0C = quad->third;
    frame->v1_0E = quad->fourth;
    frame->key_10 = (s16)state->image_10;
    frame->pad_12 = 0;
    state->sprite_18.texture_18 = state->textures_08;
    state->sprite_18.frames_1C = frame;
}

/* --- 0x8021F0EC: the fading copy of an effect (task) --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Override for src/matching/fn_8021F0EC.c (the fading copy of a status window effect,
 * spawned by window_effect_digit_task and window_effect_popping_icon_task): its payload is a copy of the parent's host
 * WindowEffect (window_effect.h), so the sprite record sprite_draw_record draws is at host
 * +0x18 and the timer and depth fields follow the host frame record; the decomp's
 * view read them at retail offsets. The task is the host header (task.h): payload in
 * slot 0, the event in slot 1. status_window_set_alpha_and_tint is declared with its definition's
 * parameter order (mode, then value), which retail's registers make the same call.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010 (private payloads).
 *
 * Without ship_battle_model, states below 2 go to 2. State 0 ends the effect without a
 * texture list or texture, else takes the event's duration as its count and the
 * payload's depth as the task priority; state 1 grows the scale by the event's steps
 * (kind 1), fades the alpha from the event's value toward 0 and ends when the count
 * runs out, drawing the sprite through a pushed render context. 2 and 3 end the task.
 */

/*
 * window_effect_fading_copy_task: the fading copy of a status window effect.
 * Game: the fading trail a digit or icon effect leaves on a battle or ship battle status window.
 * In: self, the task (its WindowEffect in slot 0, which names the window).
 * Out: nothing.
 * Side effects: as above. With --widescreen it is drawn under the edge pin its window
 *   was last drawn under (skies_widescreen_pin_recall; port only, off by default), so
 *   it stays on the window.
 * Confirmed: read from code; the ship battle damage digits (s35 replay, frame 32600), docs/widescreen.md "Edge pinning".
 */
void window_effect_fading_copy_task(SkiesTask *self)
{
    const int skies_pin = skies_widescreen_pin_recall(((WindowEffect *)self->slots[0])->window_00); /* skies: --widescreen edge pin */
    WindowEffect *inner = self->slots[0];
    WindowEffectEvent *event = self->slots[1];
    s32 updated = 0;
    DrawContext context;
    f32 phase;

    if (ship_battle_model == 0 && self->state <= 1) {
        self->state = 2;
    }
    switch (self->state) {
    case 0:
        if (inner->textures_08 == 0 || ((u32)inner->image_10 + 0x10000) == 0xffff) {
            self->state = 2;
            break;
        }
        inner->count_70 = event->duration;
        self->priority = inner->depth_5C;
        self->state = 1;
        /* fall through */
    case 1:
        switch (event->kind) {
        case 0:
            break;
        case 1:
            inner->sprite_18.scale_x_0C = inner->sprite_18.scale_x_0C + event->first;
            inner->sprite_18.scale_y_10 = inner->sprite_18.scale_y_10 + event->second;
            break;
        }
        inner->alpha_54 = (f32)inner->count_70 * (event->third / (f32)event->duration);
        if (inner->alpha_54 <= 0.0f) {
            inner->alpha_54 = 0.0f;
        }
        inner->count_70--;
        if (inner->count_70 <= 0) {
            self->state = 2;
        }
        updated = 1;
        break;
    case 2:
        self->state = 3;
        break;
    case 3:
        self->flags |= 0x40;
        break;
    }

    if (updated == 1) {
        draw_context_init_default(&context);
        inner->sprite_18.angle_14 = (s32)(182.04445f * inner->phase_58);
        status_window_set_alpha_and_tint(&context, inner->kind_72, inner->alpha_54);
        phase = (f32)((0.01f + inner->depth_5C) - 0.001 * (f64)inner->delay_62);
        if (draw_context_push(&context) != 0) {
            sprite_draw_record(&inner->sprite_18, 0, 0x23, screen_depth_map_range(phase));
            draw_context_pop(0);
        }
    }
    skies_widescreen_pin(skies_pin);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8021F330: a digit effect (task) --- */

/*
 * Override for src/matching/fn_8021F330.c (a status window's digit effect task, the
 * callback effect_task_callbacks[3] that status_window_spawn_digit_tasks spawns): its payload is the host
 * WindowEffect (window_effect.h) its creator allocates, with the sprite record at host
 * +0x18 that sprite_draw_record draws and the frame table a host pointer in it; the decomp's
 * view put the frame pointer at host +0x30 and every later field 8 bytes past its
 * creator's. The window is the host status window, so its effect timer (retail +0x1FC)
 * is at host +0x204. The task is the host header (task.h): payload in slot 0, the
 * child's event in slot 1. The child window_effect_fading_copy_task gets a copy of the payload at its
 * sizeof, with its frame table pointed at its own copy of the frame record: retail
 * leaves it on the parent's, whose frame never changes after state 0, so the drawing
 * is the same and the child no longer reads the parent's payload after the parent is
 * freed. status_window_set_alpha_and_tint is declared with its definition's parameter order (mode, then
 * value), which retail's registers make the same call.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010 (private payloads).
 *
 * State 0 ends the effect (clearing window flag 0x10000000) without a texture list or
 * texture, else sets the 13x16 frame of the digit's atlas cell, full scale, a wait of
 * three frames per position and a 40-frame count, and waits (2) or runs (1). State 1
 * holds window flag 0x400000, bounces the digit up during its first 20 frames, spawns
 * a fading, growing copy (window_effect_fading_copy_task) 10 frames in, fades in and moves to 3 after
 * 20 frames; 3 counts out and then clears 0x400000, sets 0x200000 and a 10-frame window
 * timer. 4 and 5 end the task. Running states place the digit after the window's text
 * position and draw it through a pushed render context.
 */

/*
 * window_effect_digit_task: a status window digit effect.
 * Game: one digit of a number that pops onto a status window (the damage dealt to an enemy ship, on its tag).
 * In: self, the task (its WindowEffect in slot 0, which names the window).
 * Out: nothing.
 * Side effects: as above. With --widescreen it is drawn under the edge pin its window
 *   was last drawn under (skies_widescreen_pin_recall; port only, off by default), so
 *   it stays on the window.
 * Departure: a number's first digit isn't drawn in the tick it starts. A new task runs at priority 0
 *   and this one sets its own only as it runs, so retail draws it before the battle's effects in that
 *   tick and after them in every later one. At alpha 0.1 it can hardly be seen, but it writes depth, and
 *   the fire or flash drawn after it is cut out in its shape for one tick. With --cel-shade the
 *   outlines, drawn at the frame's first 2D draw, came too early and were lost. Its later digits
 *   already draw nothing in that tick. All else it does then is retail's.
 * Confirmed: the s35 replay's ship battle damage digits (frame 32600) at 4:3, 16:9 and 21:9; docs/widescreen.md "Edge pinning".
 *   The cut-out: seven of seven numbers over a bright effect in Dolphin, Rokwyrm's battle (2026-12-31).
 *   The departure: that battle and a ship battle, plain and --cel-shade, and eight replay routes that
 *   play the same as before it (2026-12-31).
 */
void window_effect_digit_task(SkiesTask *self)
{
    const int skies_pin = skies_widescreen_pin_recall(((WindowEffect *)self->slots[0])->window_00); /* skies: --widescreen edge pin */
    WindowEffect *inner = self->slots[0];
    s32 updated = 0;
    s32 vertical_adjustment = 0;
    const int skies_first_run = self->state == 0; /* skies: see "Departure" above */

    switch (self->state) {
    case 0:
        if (inner->textures_08 == 0 || ((u32)inner->image_10 + 0x10000) == 0xffff) {
            inner->window_00->flags_00 &= 0xEFFFFFFF;
            self->state = 4;
            break;
        } else {
            EffectPair pair;
            EffectQuad quad;

            pair.first = 0x0d;
            pair.second = 0x10;
            quad.first = (inner->digit_66 % 4) * 0x38;
            quad.second = (inner->digit_66 / 4) * 0x44;
            quad.third = quad.first + 0x34;
            quad.fourth = quad.second + 0x40;
            window_effect_set_sprite_frame(inner, &pair, &quad, 0);

            inner->sprite_18.scale_x_0C = 1.0f;
            inner->sprite_18.scale_y_10 = 1.0f;
            inner->wait_64 = inner->slot_68 * 3;
            inner->alpha_54 = 0.0f;
            inner->phase_58 = 0.0f;
            inner->count_70 = 0x28;
            inner->sprite_18.z_08 = 0.0f;
            self->priority = inner->depth_5C;
            if (inner->wait_64 == 0) {
                self->state = 1;
            } else {
                self->state = 2;
                inner->count_70--;
                inner->wait_64--;
                break;
            }
        }
        /* fall through */
    case 1:
        {
            StatusWindow *window = inner->window_00;
            window->flags_00 = window->flags_00 | 0x00400000;
        }
        if (inner->count_70 > 0x14 - inner->slot_68 * 3) {
            s32 angle = (0x28 - inner->slot_68 * 3) - inner->count_70;
            f32 sampled = angle_sine_16bit((s32)(182.04445f *
                                           (9.0f * angle)));
            vertical_adjustment = (s32)(10.0f * sampled);
        }
        if (inner->count_70 == 0x1e - inner->slot_68 * 3) {
            WindowEffectEvent event;
            void *new_input;
            SkiesTask *spawned;
            WindowEffect *old_inner;
            WindowEffect *new_inner;

            event.kind = 1;
            event.duration = 0x0a;
            event.first = 0.2f;
            event.second = 0.2f;
            event.third = 1.0f;
            old_inner = self->slots[0];
            spawned = task_set_task(task_layer4, window_effect_fading_copy_task);
            spawned->slots[0] = arena_allocate_tracked(sizeof(WindowEffect));
            memset(spawned->slots[0], 0, sizeof(WindowEffect));
            spawned->slots[1] = arena_allocate_tracked(sizeof(WindowEffectEvent));
            memset(spawned->slots[1], 0, sizeof(WindowEffectEvent));
            new_inner = spawned->slots[0];
            new_input = spawned->slots[1];
            words_copy_block(new_inner, old_inner, sizeof(WindowEffect));
            words_copy_block(new_input, &event, sizeof(WindowEffectEvent));
            new_inner->sprite_18.frames_1C = &new_inner->frame_40;
            new_inner->delay_62 = 0;
        }
        inner->alpha_54 = inner->alpha_54 + 0.1f;
        if (inner->alpha_54 >= 1.0f) {
            inner->alpha_54 = 1.0f;
        }
        inner->count_70--;
        if (inner->count_70 < 0x14 - inner->slot_68 * 3) {
            inner->phase_58 = 0.0f;
            inner->sprite_18.scale_y_10 = 1.0f;
            inner->sprite_18.scale_x_0C = 1.0f;
            self->state = 3;
        }
        updated = 1;
        break;

    case 2:
        {
            StatusWindow *window = inner->window_00;
            window->flags_00 = window->flags_00 | 0x00400000;
        }
        inner->count_70--;
        inner->wait_64--;
        if (inner->wait_64 <= 0) {
            self->state = 1;
        }
        updated = 1;
        break;

    case 3:
        {
            StatusWindow *window = inner->window_00;
            window->flags_00 = window->flags_00 | 0x00400000;
        }
        inner->count_70--;
        if (inner->count_70 < 0) {
            inner->window_00->flags_00 &= 0xFFBFFFFF;
            inner->window_00->flags_00 = inner->window_00->flags_00 | 0x00200000;
            inner->window_00->timer_204 = 0x0a;
            self->state = 4;
        }
        updated = 1;
        break;

    case 4:
        self->state = 5;
        break;

    case 5:
        self->flags |= 0x40;
        break;
    }

    if (updated == 1 && !skies_first_run) { /* skies: not before its priority has placed it */
        DrawContext context;
        f32 phase;

        inner->sprite_18.x_00 = inner->window_00->box_78.text_x_18 +
                                (f32)(inner->slot_68 * 0x0d) +
                                (f32)(inner->sprite_18.frames_1C->w_00 / 2);
        inner->sprite_18.y_04 = inner->window_00->box_78.text_y_1C +
                                (f32)(inner->sprite_18.frames_1C->h_02 / 2);
        inner->sprite_18.y_04 -= (f32)(s16)vertical_adjustment;
        draw_context_init_default(&context);
        status_window_set_alpha_and_tint(&context, inner->kind_72, inner->alpha_54);
        phase = inner->depth_5C - 0.05f;
        if (main_mode == 6) {
            if (ship_battle_model != 0 && main_mode_states[MAIN_MODE_FIELD] != 0x0f &&
                draw_context_push(&context) != 0) {
                phase = screen_depth_map_range(phase);
                sprite_draw_record(&inner->sprite_18, 0, 0x22, phase);
                draw_context_pop(0);
            }
        } else {
            if (draw_context_push(&context) != 0) {
                phase = screen_depth_map_range(phase);
                sprite_draw_record(&inner->sprite_18, 0, 0x22, phase);
                draw_context_pop(0);
            }
        }
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x8021F8A8: the pulsing icon effect (task) --- */

#pragma STDC FP_CONTRACT ON /* retail built this function's file with -fp_contract on (decision 0013) */
/*
 * Override for src/matching/fn_8021F8A8.c (a status window's pulsing icon effect, the
 * callback effect_task_callbacks[2] that status_window_draw_layout spawns for layout 9): its payload is the
 * host WindowEffect (window_effect.h) its creator allocates, with the sprite record at
 * host +0x18 that sprite_draw_record draws; the decomp's view read its fields at retail
 * offsets past the two host pointers. The window is the host status window, so its
 * effect timer (retail +0x1FC) is at host +0x204; the item anchors keep retail +0x9C.
 * The task is the host header (task.h), payload in slot 0.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010 (private payloads).
 *
 * State 0 ends the effect (clearing window flag 0x10000000) without a texture
 * list or texture, else sets a 24x24 frame on the icon's item, full scale, a 30-frame
 * count and waits its delay (2) or runs (1). State 1 holds window flag 0x1000000 and
 * pulses the scale with a decaying sine until the count runs out; 3 counts down once
 * more, then clears 0x1000000, sets 0x200000 and a 30-frame window timer. 4 and 5 end
 * the task. Running states draw the sprite on the item through a pushed render
 * context.
 */

/*
 * window_effect_pulsing_icon_task: the pulsing icon effect.
 * Game: an item icon on a status window that pulses.
 * In: self, the task (its WindowEffect in slot 0, which names the window).
 * Out: nothing.
 * Side effects: as above. With --widescreen it is drawn under the edge pin its window
 *   was last drawn under (skies_widescreen_pin_recall; port only, off by default), so
 *   it stays on the window.
 * Confirmed: read from code; docs/widescreen.md "Edge pinning".
 */
void window_effect_pulsing_icon_task(SkiesTask *self)
{
    const int skies_pin = skies_widescreen_pin_recall(((WindowEffect *)self->slots[0])->window_00); /* skies: --widescreen edge pin */
    WindowEffect *inner = self->slots[0];
    f32 *anchor;
    s32 updated = 0;
    StatusWindow *resource = inner->window_00;
    anchor = EFFECT_ANCHOR(resource, inner->slot_68);
    switch (self->state)
    {
    case 0:
        if (inner->textures_08 == 0 || ((u32)inner->image_10 + 0x10000) == 0xffff)
        {
            resource->flags_00 = resource->flags_00 & 0xefffffff;
            self->state = 4;
            break;
        }
        else
        {
            EffectPair pair;
            EffectQuad quad;
            pair.second = 24;
            pair.first = 24;
            quad.second = 0;
            quad.first = 0;
            quad.fourth = 192;
            quad.third = 192;
            window_effect_set_sprite_frame(inner, &pair, &quad, 0);
            inner->sprite_18.x_00 = 12.0f + anchor[1];
            inner->sprite_18.y_04 = 12.0f + anchor[2];
            inner->sprite_18.scale_x_0C = 1.0f;
            inner->sprite_18.scale_y_10 = 1.0f;
            inner->wait_64 = inner->delay_62;
            inner->alpha_54 = 1.0f;
            inner->phase_58 = 0.0f;
            inner->count_70 = 30;
            self->priority = inner->depth_5C;
            inner->sprite_18.z_08 = 0.0f;
            if (inner->wait_64 == 0)
                self->state = 1;
            else
            {
                self->state = 2;
                inner->wait_64--;
                break;
            }
        }
    /* State zero deliberately falls through when no delay remains. */
    case 1:
        inner->window_00->flags_00 = inner->window_00->flags_00 | 0x01000000;
        inner->count_70--;
        if (inner->count_70 <= 0)
            self->state = 3;
        inner->phase_58 += 30.0f;
        if (inner->phase_58 >= 360.0f)
            inner->phase_58 -= 360.0f;
        {
            f32 scaled = (5.0f / (f32)(30 - inner->count_70)) * angle_sine_16bit((s32)(182.04445f * inner->phase_58));
            f32 offset = 1.0f + scaled;
            inner->sprite_18.scale_x_0C = offset;
            inner->sprite_18.scale_y_10 = offset;
        }
        updated = 1;
        break;
    case 2:
        resource->flags_00 = resource->flags_00 | 0x01000000;
        inner->sprite_18.scale_x_0C = 1.0f;
        inner->sprite_18.scale_y_10 = 1.0f;
        inner->wait_64--;
        if (inner->wait_64 <= 0)
            self->state = 1;
        updated = 1;
        break;
    case 3:
        resource->flags_00 = resource->flags_00 | 0x01000000;
        inner->count_70--;
        if (inner->count_70 < 0)
        {
            inner->window_00->flags_00 = inner->window_00->flags_00 & ~0x01000000;
            inner->window_00->flags_00 = inner->window_00->flags_00 | 0x00200000;
            inner->window_00->timer_204 = 30;
            self->state = 4;
        }
        updated = 1;
        break;
    case 4:
        self->state = 5;
        break;
    case 5:
        self->flags |= 0x40;
        break;
    }
    if (updated == 1)
    {
        DrawContext context;
        f32 depth;
        inner->sprite_18.x_00 = 12.0f + anchor[1];
        inner->sprite_18.y_04 = 12.0f + anchor[2];
        draw_context_init_default(&context);
        context.alpha = inner->alpha_54;
        context.red = 1.0f;
        context.green = 1.0f;
        context.blue = 1.0f;
        depth = (0.01f + inner->depth_5C) - 0.001 * inner->delay_62;
        if (draw_context_push(&context))
        {
            sprite_draw_record(&inner->sprite_18, 0, 0x22, screen_depth_map_range(depth));
            draw_context_pop(0);
        }
    }
    skies_widescreen_pin(skies_pin);
}
#pragma STDC FP_CONTRACT OFF

/* --- 0x8021FC5C: one row of the sweeping icon effect (task) --- */

/*
 * Override for src/matching/fn_8021FC5C.c (one row of a status window's sweeping icon
 * effect, the callback effect_task_callbacks[1] that status_window_draw_layout spawns 24 times per item): its
 * payload is the host WindowEffect (window_effect.h) its creator allocates, with the
 * sprite record at host +0x18 that sprite_draw_record draws; the decomp's view read its
 * fields at retail offsets past the two host pointers. The window is the host status
 * window, so its effect timer (retail +0x1FC) is at host +0x204; the item anchors keep
 * retail +0x9C. The task is the host header (task.h), payload in slot 0.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010 (private payloads).
 *
 * State 0 ends the effect (clearing window flag 0x10000000) without a texture list or
 * texture, else holds window flag 0x4000000, sets a 24x1 frame on the row's line of
 * the item's icon, full scale, a 20-frame count and waits 30 frames plus the row (2)
 * or runs (1). State 1 holds the flag, fades out over the last frames and sways the
 * row sideways with a decaying wave; when the count runs out it moves to 3, which
 * clears 0x4000000, sets 0x200000 and a 30-frame window timer. 4 and 5 end the task.
 * Running states draw the row on the item through a pushed render context.
 */

/*
 * window_effect_sweeping_icon_row_task: one row of the sweeping icon effect.
 * Game: a row of item icons that sweeps across a status window.
 * In: self, the task (its WindowEffect in slot 0, which names the window).
 * Out: nothing.
 * Side effects: as above. With --widescreen it is drawn under the edge pin its window
 *   was last drawn under (skies_widescreen_pin_recall; port only, off by default), so
 *   it stays on the window.
 * Confirmed: read from code; docs/widescreen.md "Edge pinning".
 */
void window_effect_sweeping_icon_row_task(SkiesTask *self)
{
    const int skies_pin = skies_widescreen_pin_recall(((WindowEffect *)self->slots[0])->window_00); /* skies: --widescreen edge pin */
    WindowEffect *inner = self->slots[0];
    f32 *anchor;
    s32 updated = 0;
    f32 adjustment = 0.0f;
    StatusWindow *resource = inner->window_00;
    anchor = EFFECT_ANCHOR(resource, inner->slot_68);
    switch (self->state)
    {
    case 0:
        if (inner->textures_08 == 0 || ((u32)inner->image_10 + 0x10000) == 0xffff)
        {
            resource->flags_00 = resource->flags_00 & 0xefffffff;
            self->state = 4;
            break;
        }
        else
        {
            EffectPair pair;
            EffectQuad quad;
            inner->window_00->flags_00 = inner->window_00->flags_00 | 0x04000000;
            pair.first = 24;
            pair.second = 1;
            quad.first = 0;
            quad.second = (24 - inner->delay_62) * 8 - 7;
            quad.third = 192;
            quad.fourth = (24 - inner->delay_62) * 8;
            window_effect_set_sprite_frame(inner, &pair, &quad, 6);
            inner->sprite_18.x_00 = 12.0f + anchor[1];
            inner->sprite_18.y_04 = anchor[2] + (24 - inner->delay_62);
            inner->sprite_18.scale_x_0C = 1.0f;
            inner->sprite_18.scale_y_10 = 1.0f;
            inner->wait_64 = inner->delay_62 + 30;
            inner->alpha_54 = 1.0f;
            inner->phase_58 = 0.0f;
            inner->count_70 = 20;
            self->priority = inner->depth_5C;
            inner->sprite_18.z_08 = 0.0f;
            if (inner->wait_64 == 0)
                self->state = 1;
            else
            {
                self->state = 2;
                inner->wait_64--;
                break;
            }
        }
    /* State zero deliberately falls through when no delay remains. */
    case 1:
        inner->window_00->flags_00 = inner->window_00->flags_00 | 0x04000000;
        inner->count_70--;
        if (inner->count_70 < 5)
        {
            inner->alpha_54 -= 0.2f;
            if (inner->alpha_54 >= 1.0f)
                inner->alpha_54 = 1.0f;
        }
        inner->phase_58 += 60.0f;
        if (inner->phase_58 >= 360.0f)
            inner->phase_58 -= 360.0f;
        if (inner->count_70 != 0)
        {
            f32 wave = angle_cosine_16bit((s32)(182.04445f * inner->phase_58));
            adjustment = (f32)(24 / inner->count_70) * wave;
        }
        if (inner->count_70 < 0)
        {
            adjustment = 0.0f;
            inner->alpha_54 = adjustment;
            inner->phase_58 = adjustment;
            inner->sprite_18.scale_y_10 = 1.0f;
            inner->sprite_18.scale_x_0C = 1.0f;
            self->state = 3;
        }
        updated = 1;
        break;
    case 2:
        inner->window_00->flags_00 = inner->window_00->flags_00 | 0x04000000;
        inner->wait_64--;
        if (inner->wait_64 <= 0)
            self->state = 1;
        updated = 1;
        break;
    case 3:
        inner->window_00->flags_00 = inner->window_00->flags_00 & ~0x04000000;
        inner->window_00->flags_00 = inner->window_00->flags_00 | 0x00200000;
        inner->window_00->timer_204 = 30;
        self->state = 4;
        break;
    case 4:
        self->state = 5;
        break;
    case 5:
        self->flags |= 0x40;
        break;
    }
    if (updated == 1)
    {
        DrawContext context;
        f32 depth;
        f32 horizontal = 12.0f + anchor[1];
        horizontal += adjustment;
        inner->sprite_18.x_00 = horizontal;
        inner->sprite_18.y_04 = anchor[2] + (24 - inner->delay_62);
        draw_context_init_default(&context);
        inner->sprite_18.angle_14 = 0;
        context.alpha = inner->alpha_54;
        context.red = 1.0f;
        context.green = 1.0f;
        context.blue = 1.0f;
        depth = 0.01f + inner->depth_5C;
        if (draw_context_push(&context))
        {
            sprite_draw_record(&inner->sprite_18, 0, 0x22, screen_depth_map_range(depth));
            draw_context_pop(0);
        }
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x80220074: the popping icon effect (task) --- */

/*
 * Override for src/matching/fn_80220074.c (a status window's popping icon effect, the
 * callback effect_task_callbacks[0] that status_window_draw_layout spawns for layouts 4 and 5): its payload
 * is the host WindowEffect (window_effect.h) its creator allocates, with the sprite
 * record at host +0x18 that sprite_draw_record draws and the frame table a host pointer in
 * it; the decomp's view put the frame pointer at host +0x30 and read the other fields
 * at retail offsets past the two host pointers. The window is the host status window,
 * so its effect timer (retail +0x1FC) is at host +0x204; the item anchors keep retail
 * +0x9C. The task is the host header (task.h): payload in slot 0, a child's event in
 * slot 1. Each child window_effect_fading_copy_task gets a copy of the payload at its sizeof, with its
 * frame table pointed at its own copy of the frame record: retail leaves it on the
 * parent's, whose frame never changes after state 0, so the drawing is the same and
 * the child no longer reads the parent's payload after the parent is freed.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0009 (task header); Decision 0010 (private payloads).
 *
 * State 0 ends the effect (clearing window flag 0x10000000) without a texture list or
 * texture, else sets a 24x24 frame centred on the icon's item, a 20-frame count and
 * waits its delay (2) or runs (1). State 1 holds the flag and pops the scale on a sine
 * curve, spawning a fading copy (window_effect_fading_copy_task, mode 0, 10 frames) each frame until the
 * count drops below 10, then moves to 3, which counts out and clears the flag, sets
 * 0x200000 and a 30-frame window timer. 4 and 5 end the task. Running states draw the
 * sprite on the item through a pushed render context.
 */

#pragma STDC FP_CONTRACT ON /* retail: #pragma fp_contract on (decision 0013) */
static inline void spawn_child(SkiesTask *parent, const WindowEffectEvent *input,
                               f32 delay) {
    WindowEffect *inner;
    WindowEffect *source = parent->slots[0];
    SkiesTask *child = task_set_task(task_layer4, window_effect_fading_copy_task);
    void *child_input;
    child->slots[0] = arena_allocate_tracked(sizeof(WindowEffect));
    memset(child->slots[0], 0, sizeof(WindowEffect));
    child->slots[1] = arena_allocate_tracked(sizeof(WindowEffectEvent));
    memset(child->slots[1], 0, sizeof(WindowEffectEvent));
    inner = child->slots[0];
    child_input = child->slots[1];
    words_copy_block(inner, source, sizeof(WindowEffect));
    words_copy_block(child_input, input, sizeof(WindowEffectEvent));
    inner->sprite_18.frames_1C = &inner->frame_40;
    inner->delay_62 = (s32)delay;
}
/*
 * window_effect_popping_icon_task: the popping icon effect.
 * Game: an item icon that pops onto a status window.
 * In: self, the task (its WindowEffect in slot 0, which names the window).
 * Out: nothing.
 * Side effects: as above. With --widescreen it is drawn under the edge pin its window
 *   was last drawn under (skies_widescreen_pin_recall; port only, off by default), so
 *   it stays on the window.
 * Confirmed: read from code; docs/widescreen.md "Edge pinning".
 */
void window_effect_popping_icon_task(SkiesTask *self) {
    const int skies_pin = skies_widescreen_pin_recall(((WindowEffect *)self->slots[0])->window_00); /* skies: --widescreen edge pin */
    WindowEffect *inner = self->slots[0];
    f32 *anchor;
    s32 updated = 0;
    StatusWindow *resource = inner->window_00;
    anchor = EFFECT_ANCHOR(resource, inner->slot_68);
    switch (self->state) {
    case 0:
        if (inner->textures_08 == 0 || ((u32)inner->image_10 + 0x10000) == 0xffff) {
            resource->flags_00 = resource->flags_00 & 0xefffffff;
            self->state = 4;
            break;
        } else {
            EffectPair pair;
            EffectQuad quad;
            pair.first = pair.second = 24;
            quad.first = quad.second = 0;
            quad.third = quad.fourth = 192;
            window_effect_set_sprite_frame(inner, &pair, &quad, 0);
            inner->sprite_18.x_00 = anchor[1] + inner->sprite_18.frames_1C->w_00 / 2;
            inner->sprite_18.y_04 = anchor[2] + inner->sprite_18.frames_1C->h_02 / 2;
            inner->sprite_18.scale_x_0C = 5.0f;
            inner->sprite_18.scale_y_10 = 5.0f;
            inner->wait_64 = inner->delay_62;
            inner->alpha_54 = 1.0f;
            inner->phase_58 = 0.0f;
            inner->count_70 = 20;
            self->priority = inner->depth_5C;
            inner->sprite_18.z_08 = 0.0f;
            if (inner->wait_64 == 0)
                self->state = 1;
            else {
                self->state = 2;
                inner->wait_64--;
                break;
            }
        }
    case 1:
        inner->window_00->flags_00 = inner->window_00->flags_00 | 0x10000000;
        inner->sprite_18.scale_x_0C =
            5.0f -
            4.0f * angle_sine_16bit((s32)(182.04445f *
                                             (90.0f -
                                              9.0f * (inner->count_70 - 10))));
        inner->sprite_18.scale_y_10 =
            5.0f -
            4.0f * angle_sine_16bit((s32)(182.04445f *
                                             (90.0f -
                                              9.0f * (inner->count_70 - 10))));
        inner->count_70--;
        if (inner->count_70 < 10) {
            inner->phase_58 = 0.0f;
            inner->sprite_18.scale_y_10 = 1.0f;
            inner->sprite_18.scale_x_0C = 1.0f;
            self->state = 3;
        } else {
            WindowEffectEvent input;
            /* Mode zero does not consume first or second (the scale steps). */
            input.kind = 0;
            input.duration = 10;
            input.third = 0.5f;
            spawn_child(self, &input, (f32)inner->count_70);
        }
        updated = 1;
        break;
    case 2:
        inner->window_00->flags_00 = inner->window_00->flags_00 | 0x10000000;
        inner->wait_64--;
        if (inner->wait_64 <= 0)
            self->state = 1;
        updated = 1;
        break;
    case 3:
        inner->window_00->flags_00 = inner->window_00->flags_00 | 0x10000000;
        inner->count_70--;
        if (inner->count_70 < 0) {
            inner->window_00->flags_00 = inner->window_00->flags_00 & 0xefffffff;
            inner->window_00->flags_00 = inner->window_00->flags_00 | 0x00200000;
            inner->window_00->timer_204 = 30;
            self->state = 4;
        }
        updated = 1;
        break;
    case 4:
        self->state = 5;
        break;
    case 5:
        self->flags |= 0x40;
        break;
    }
    if (updated == 1) {
        DrawContext context;
        f32 depth;
        inner->sprite_18.x_00 = anchor[1] + inner->sprite_18.frames_1C->w_00 / 2;
        inner->sprite_18.y_04 = anchor[2] + inner->sprite_18.frames_1C->h_02 / 2;
        draw_context_init_default(&context);
        inner->sprite_18.angle_14 = (s32)(182.04445f * inner->phase_58);
        context.alpha = inner->alpha_54;
        context.red = 1.0f;
        context.green = 1.0f;
        context.blue = 1.0f;
        depth = (0.01f + inner->depth_5C) - 0.001 * inner->delay_62;
        if (draw_context_push(&context)) {
            sprite_draw_record(&inner->sprite_18, 0, 0x22, screen_depth_map_range(depth));
            draw_context_pop(0);
        }
    }
    skies_widescreen_pin(skies_pin);
}

/* --- 0x802205C8: an effect task callback by index --- */

void* window_effect_task_by_index(int index_wide) { s16 index = (s16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    return effect_task_callbacks[index];
}
