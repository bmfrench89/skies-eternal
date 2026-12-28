/*
 * capture: the capture texture, a copy of the frame kept as a texture.
 *
 * The capture texture is texture 0x1869E in the texture cache, with its own
 * one-entry list (default_texture_list) and name record (capture_texture). capture_find_or_setup_texture finds
 * or creates it and capture_reload_texture reloads it from its file; capture_copy_frame copies the
 * frame buffer into it, capture_draw_overlay draws it over the whole screen (the frozen
 * picture behind a menu or a transition), and capture_release_texture releases it.
 */

#include "guest.h"
#include "render_texture.h"
#include "scene_hooks.h"

typedef signed int s32;

typedef unsigned int u32;
typedef float f32;
typedef unsigned char u8;
typedef unsigned short u16;

/* The capture texture's name record (capture_texture) and the three words after it. */
typedef struct CaptureTexture {
    TextureName name;
    u32 words_0C[3];
} CaptureTexture;

typedef struct OverlayVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    u32 color;
} OverlayVertex;

_Static_assert(sizeof(CaptureTexture) == 0x18, "capture_texture keeps its retail 0x18 bytes");

extern CaptureTexture capture_texture;
extern char capture_texture_descriptor[];
extern void *capture_file_name;
extern TextureList default_texture_list;
extern TextureRecord *texture_cache_records;
extern s32 texture_cache_found_index;
extern s32 render_texture_live_count;
extern s32 screen_height_pixels;
extern s32 screen_width_pixels;

extern void DCInvalidateRange(void *addr, u32 nBytes);
extern s32 draw_context_pop(void *state);
extern s32 draw_context_push(const void *state);
extern void draw_context_init_default(void *state);
extern void *file_load_whole(void *path);
extern s32 file_exists_on_disc(void *context);
extern void video_end_frame(void);
extern f32 screen_depth_map_range(f32 depth);
extern void arena_free_list0_clone(void *value);
extern TextureRecord *texture_cache_create_empty(u32 id, u16 format_wide, u16 width_wide, u16 height_wide);
extern s32 texture_cache_register_gvr(TextureName *name, u32 id, void *file_data);
extern void texture_cache_clear_record(TextureRecord *entry);
extern void fn_8024E0A0(void);
extern void fn_8024E938(u16 x, u16 y, u16 width, u16 height);
extern void fn_8024EA04(u16 width, u16 height, u32 format, s32 mode);
extern void fn_8024F2F0(void *pixels, s32 mode);
extern void fn_80250850(void);
extern void primitive_textured_strip_2d(const OverlayVertex *vertices, s32 count, s32 enabled);
extern void render_set_texture_filter(s32 mode);
extern s32 render_texture_release_list(TextureList *manager);
extern void render_texture_fill_name(TextureName *name, void *descriptor, s32 id, s32 flags);
extern void render_texture_fill_descriptor(void *descriptor, void *image, s32 format, s32 width, s32 height);
extern s32 render_texture_bind_by_key(u32 key);
extern s32 render_texture_free_slot_image(TextureRecord *entry);
extern void render_texture_invalidate_entry(s32 mode);
extern void render_texture_select_list(void *resource);

void capture_draw_overlay(f32 depth, f32 opacity);
void capture_copy_frame(void);
void capture_release_texture(void);
s32 capture_reload_texture(void);
s32 capture_find_or_setup_texture(s32 create_if_missing);

/* --- 0x80226BD0: draw the full-screen copy overlay --- */

/*
 * Whole-function asm in the decomp, written from its C reference and the
 * arithmetic of the asm. The screen-copy state `capture_texture` keeps its retail
 * layout (config/data_layouts.json), so its texture word at +0x08 holds a guest
 * address, only tested against 0 here; the render-state record is the 0x28-byte
 * block of ten words the render-state helpers take.
 * porting rules: "Assembly-owned replacement boundaries" (capture_draw_overlay); "ABI and data
 * assumptions to preserve now"; Decision 0008.
 *
 * Returns unless the capture texture word is set. Initialises a render-state record
 * (draw_context_init_default), sets its words +0x1C/+0x20 to 10/11, pushes it (draw_context_push) and
 * selects mode 0 (render_set_texture_filter). The colour is (u8sat(opacity * 255) << 24) |
 * 0xFFFFFF at z = screen_depth_map_range(depth); the four {x, y, z, u, v, colour} vertices are
 * (0, 0, 0, 0) (0, 480, 0, 0.9375) (640, 0, 0.625, 0) (640, 480, 0.625, 0.9375),
 * drawn blended (primitive_textured_strip_2d) after selecting the capture texture 99998
 * (render_texture_bind_by_key); then the render state is popped (draw_context_pop(0)). Retail stores the
 * alpha through the GQR2 u8 fast cast (psq_st), which truncates toward zero and
 * saturates to 0..255, as below.
 */

static u32 u8sat(f32 value)
{
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= 255.0f) {
        return 255;
    }
    return (u32)value;
}

void capture_draw_overlay(f32 depth, f32 opacity)
{
    OverlayVertex vertices[4];
    u32 state[10];
    u32 color;
    f32 z;
    s32 i;

    if (capture_texture.name.record_08 == 0) {
        return;
    }

    draw_context_init_default(state);
    state[7] = 10;
    state[8] = 11;
    draw_context_push(state);
    render_set_texture_filter(0);

    color = (u8sat(opacity * 255.0f) << 24) | 0x00FFFFFFu;
    z = screen_depth_map_range(depth);

    vertices[0].x = 0.0f;
    vertices[0].y = 0.0f;
    vertices[0].u = 0.0f;
    vertices[0].v = 0.0f;
    vertices[1].x = 0.0f;
    vertices[1].y = 480.0f;
    vertices[1].u = 0.0f;
    vertices[1].v = 0.9375f;
    vertices[2].x = 640.0f;
    vertices[2].y = 0.0f;
    vertices[2].u = 0.625f;
    vertices[2].v = 0.0f;
    vertices[3].x = 640.0f;
    vertices[3].y = 480.0f;
    vertices[3].u = 0.625f;
    vertices[3].v = 0.9375f;
    for (i = 0; i < 4; i++) {
        vertices[i].z = z;
        vertices[i].color = color;
    }

    render_texture_bind_by_key(99998);
    primitive_textured_strip_2d(vertices, 4, 1);
    draw_context_pop(0);
}

/* --- 0x80226D14: copy the frame into the capture texture --- */

/*
 * Departure from the decomp: the capture texture's list default_texture_list (8 bytes), its name record (12 bytes), the
 * cache's 0x18-byte record and its 0x48-byte slot keep their retail layout
 * (config/data_layouts.json, capture_find_or_setup_texture), so the chain list -> name record (+0x00)
 * -> cache record (+0x08) -> slot (+0x0C) and the slot's pixel word (+0x20) are guest
 * addresses (guest.h), read with HOST(). The decomp declared default_texture_list a pointer to
 * the name record and every link a host pointer.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Binds the capture texture (render_texture_select_list, render_texture_invalidate_entry), invalidates its pixels, and
 * copies the whole screen_width_pixels x screen_height_pixels frame into them at the slot's size and
 * format (GXSetTexCopySrc/Dst, GXCopyTex), then syncs (fn_8024E0A0, fn_80250850).
 */

static inline TextureSlot *capture_slot(void)
{
    TextureName *name = HOST(default_texture_list.names_00);
    TextureRecord *record = HOST(name->record_08);

    return HOST(record->slot_0C);
}

static void capture(s32 clear)
{
    void *pixels = HOST(capture_slot()->image_04.data_1C);

    skies_scene_barrier(); /* port: the frame is read: what waits is drawn first (decision 0054) */
    render_texture_select_list(&default_texture_list);
    render_texture_invalidate_entry(0);
    DCInvalidateRange(pixels, 0x100000);
    video_end_frame();
    fn_8024E938(0, 0, screen_width_pixels, screen_height_pixels);
    fn_8024EA04(capture_slot()->image_04.width_0C, capture_slot()->image_04.height_10, (u16)capture_slot()->image_04.format_00, 0);
    fn_8024F2F0(pixels, clear);
    fn_8024E0A0();
    fn_80250850();
}

/*
 * capture_copy_frame: copies the current frame into the 1024 x 512 capture texture.
 *
 * Game: the frame a battle intro breaks up: the swirl (screen_transition_swirl) and the shatter before a
 *   battle draw the captured frame; other callers (battle_deferred_queue_run, screen_fx1_overlay_step and others)
 *   capture for their own effects. The texture is an RGB5A3 atlas whose right part holds the
 *   world map Z panel's parchment buttons, so the copy fills only the left 640 x 480.
 * In: none. Reads the capture texture's list default_texture_list (retail layout: list -> name ->
 *   cache record -> slot, guest addresses) and the frame size screen_width_pixels x screen_height_pixels.
 * Out: nothing.
 * Side effects: binds the texture, invalidates its pixels, copies the EFB into them one to one
 *   from the first texel (GXSetTexCopySrc/Dst, GXCopyTex) with the copy's clear, and syncs.
 *   skies_capture_frame_kept, below, is the same copy without the clear.
 * Confirmed: port runs compared with Dolphin: the swirl showed a magnified corner until aurora's
 *   copy stopped scaling to the destination (by PR #44, the development notes);
 *   the world-map panel's black boxes (PR #67, the development notes "A frame copied into
 *   part of a texture leaves the rest of that texture live"); the black frame before the
 *   shatter (PR #93, the development notes "A black frame before the shatter").
 */
void capture_copy_frame(void)
{
    capture(1);
}

/*
 * The capture without the copy's clear, for the field mode's battle start
 * (src/game/field/fn_80101828.c), the one caller that captures the finished frame and
 * draws nothing over it before the frame ends. Dolphin shows that frame as drawn; the
 * port presents the frame as it stands at the end, where the clear (and aurora's
 * offscreen pass for the 1024 x 512 copy, src/sdk/gx_copy.cpp) left a black frame
 * with a white block, for one frame before every battle's shatter
 * (the development notes, "A black frame before the shatter"). The
 * shatter draws its own background from the next frame, so nothing needs the clear.
 */
void skies_capture_frame_kept(void)
{
    capture(0);
}

/* --- 0x80226DC4: release the capture texture --- */

/*
 * Departure from the decomp: the cache's
 * 0x18-byte records keep their retail layout (the table is allocated with 0x18-byte
 * records and this unit steps through it at 0x18), so a record's slot word holds a
 * guest address (guest.h); a host pointer would be read 4 bytes too far on.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Finds the record whose slot holds the capture texture id 0x1869E (recording its
 * index in texture_cache_found_index). When found and its image is freed (render_texture_free_slot_image), the record
 * and slot are cleared (texture_cache_clear_record), the capture name record's resource word
 * (capture_texture + 8) is cleared, and the live count render_texture_live_count drops when the
 * record was the last one.
 */

void capture_release_texture(void) {
    TextureRecord *entry = texture_cache_records;
    s32 i;

    for (i = 0; i < 0x400;
         entry = (TextureRecord *)((char *)entry + 0x18), i++) {
        TextureSlot *node = HOST(entry->slot_0C);
        if (node != 0 && node->key_00 == 0x1869E) {
            texture_cache_found_index = i;
            goto found;
        }
    }

    entry = 0;
found:
    if (entry != 0 && render_texture_free_slot_image(entry) == 1) {
        texture_cache_clear_record(entry);
        capture_texture.name.record_08 = 0;
        if (render_texture_live_count == texture_cache_found_index + 1) {
            render_texture_live_count--;
        }
    }
}

/* --- 0x80226EFC: reload the capture texture from its file --- */

/*
 * Departure from the decomp: the capture texture's list default_texture_list and name record capture_texture keep their
 * retail layout (8 and 12 bytes, config/data_layouts.json), as do the cache's
 * 0x18-byte records this unit steps through at 0x18, so their pointer words hold
 * guest addresses (guest.h).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Makes default_texture_list a one-entry list of capture_texture and loads the capture file
 * capture_file_name ("/field/ts000110.gvr"). When it loads, an existing cache record of
 * the capture id 0x1869E (index in texture_cache_found_index) is bound to the name record and
 * released (render_texture_release_list), the file is registered (texture_cache_register_gvr, which puts it into
 * host byte order) and freed. Returns 1 when the registration succeeded, else 0.
 */

s32 capture_reload_texture(void) {
    TextureRecord *entry;
    void *handle;
    s32 index;
    s32 result = 0;

    default_texture_list.names_00 = GUEST(&capture_texture);
    default_texture_list.count_04 = 1;

    handle = file_load_whole(capture_file_name);
    if (handle != 0) {
        entry = texture_cache_records;

#pragma unroll 4
        for (index = 0; index < 0x400; index++) {
            TextureSlot *node = HOST(entry->slot_0C);
            if (node != 0 && node->key_00 == 0x1869E) {
                texture_cache_found_index = index;
                goto found;
            }
            entry = (TextureRecord *)((char *)entry + 0x18);
        }
        entry = 0;

    found:
        capture_texture.name.record_08 = GUEST(entry);
        if (entry != 0) {
            render_texture_release_list(&default_texture_list);
        }

        if (texture_cache_register_gvr(&capture_texture.name, 0x1869E, handle) == 1) {
            result = 1;
        }
        arena_free_list0_clone(handle);
    }

    return result;
}

/* --- 0x80227068: find or set up the capture texture --- */

/*
 * Departure from the decomp: the
 * capture texture's list default_texture_list and name record capture_texture keep their retail
 * layout (8 and 12 bytes, config/data_layouts.json), as do the cache's 0x18-byte
 * records this unit steps through at 0x18, so their pointer words hold guest
 * addresses (guest.h). The descriptor capture_texture_descriptor and the empty image reach
 * render_texture_fill_descriptor and render_texture_fill_name as pointers.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Makes default_texture_list a one-entry list of capture_texture and finds the cache record of
 * the capture id 0x1869E (index in texture_cache_found_index). Without one, unless asked to
 * create it, the capture file capture_file_name ("/field/ts000110.gvr") is loaded (when
 * present) and registered (texture_cache_register_gvr, which puts it into host byte order) and
 * freed; when asked, or when the file is missing, a 1024x512 format-4 texture with
 * no image is described and created (texture_cache_create_empty). Returns 0 when that creation fails, else 1.
 */

s32 capture_find_or_setup_texture(s32 create_if_missing) {
    TextureRecord *entry;
    void *context;
    void *handle;
    s32 index;
    s32 create;

    default_texture_list.names_00 = GUEST(&capture_texture);
    default_texture_list.count_04 = 1;
    entry = texture_cache_records;

#pragma unroll 4
    for (index = 0; index < 0x400; index++) {
        TextureSlot *node = HOST(entry->slot_0C);
        if (node != 0 && node->key_00 == 0x1869E) {
            texture_cache_found_index = index;
            goto found;
        }
        entry = (TextureRecord *)((char *)entry + 0x18);
    }
    entry = 0;

found:
    create = 0;
    capture_texture.name.record_08 = GUEST(entry);
    if (entry == 0) {
        if (create_if_missing == 0) {
            context = capture_file_name;
            if (file_exists_on_disc(context) != 0) {
                handle = file_load_whole(context);
                texture_cache_register_gvr(&capture_texture.name, 0x1869E, handle);
                if (handle != 0) {
                    arena_free_list0_clone(handle);
                }
            } else {
                create = 1;
            }
        } else {
            create = 1;
        }
    }

    if (create != 0) {
        render_texture_fill_descriptor(capture_texture_descriptor, 0, 4, 0x400, 0x200);
        render_texture_fill_name(&capture_texture.name, capture_texture_descriptor, 0x1869E, 0x08800000);
        capture_texture.name.record_08 = GUEST(texture_cache_create_empty(0x1869E, 4, 0x400, 0x200));
        if (capture_texture.name.record_08 == 0) {
            return 0;
        }
    }

    return 1;
}
