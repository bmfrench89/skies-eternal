/*
 * ending: the ending sequence and the credits.
 *
 * ending_task_step is the ending sequence's task step and ending_credits the credits
 * (the sound m04s, the art in /ending/*.mll); both draw panels made of textured
 * quads (ending_draw_rect_quad, ending_draw_textured_quad) placed by the tables at the head of each.
 * ending_fill_credit_entries fills the credits' list of entries, some of them only when a game
 * flag (0x40F + id) is set.
 */

#include "guest.h"
#include "task.h"
#include "main_mode.h"
#include "pad_record.h"
#include "draw_context.h"
#include "render_state.h"

typedef unsigned int u32;

typedef float f32;
typedef unsigned char u8;
typedef unsigned short u16;
typedef signed int s32;
typedef signed char s8;

typedef struct EndingDrawRectQuadRect {
    u32 value;
    f32 coords[8];
} EndingDrawRectQuadRect;

typedef struct EndingDrawTexturedQuadTexture {
    u8 pad_00[0xC];
    GuestPtr data; /* u32 *: the texture */
} EndingDrawTexturedQuadTexture;

typedef struct EndingDrawTexturedQuadEntry {
    u32 unknown[2];
    GuestPtr texture; /* EndingDrawTexturedQuadTexture */
} EndingDrawTexturedQuadEntry;

typedef struct EndingDrawTexturedQuadTable {
    GuestPtr entries; /* EndingDrawTexturedQuadEntry[] */
} EndingDrawTexturedQuadTable;

typedef struct EndingDrawTexturedQuadSize {
    f32 width;
    f32 height;
} EndingDrawTexturedQuadSize;

typedef struct EndingDrawTexturedQuadVertex {
    f32 x, y, z, u, v;
    u32 color;
} EndingDrawTexturedQuadVertex;

typedef struct EndingPanel {
    u16 tex;
    u16 quad[4];
    u16 tex2;
    u16 quad2[2];
} EndingPanel;

typedef struct EndingLayer {
    f32 z;
    f32 alpha;
    s32 id;
    s32 sub;
    f32 x;
    f32 y;
} EndingLayer;

typedef struct EndingWork {
    s32 unk00;
    u32 timer;
    s32 unk08;
    s32 unk0C;
    u32 active;
    s32 frames;
    s32 moving;
    f32 speed;
    s32 table[0x24];
    EndingLayer layers[7];
} EndingWork;

typedef struct EndingObject {
    u8 pad00[0x18];
    u8 flags;
    u8 state;
    u8 pad1A[0x24 - 0x1A];
    EndingWork *work;
} EndingObject;

typedef struct EndingViewState {
    float values[6];
    u16 field_18;
    u16 field_1A;
    u32 field_1C;
} EndingViewState;

typedef struct EndingModelHeader {
    u8 pad00[0x20];
    GuestPtr model;
} EndingModelHeader;

typedef struct EndingResource {
    u8 pad00[4];
    GuestPtr header; /* EndingModelHeader[] */
} EndingResource;

typedef struct EndingTexture {
    EndingResource *resource;
    void *table;
} EndingTexture;

typedef struct EndingCreditsEndingTexture {
    void *unk00;
    void *table;
} EndingCreditsEndingTexture;

_Static_assert(sizeof(EndingDrawTexturedQuadEntry) == 0xC, "name records are 12 bytes");
_Static_assert(__builtin_offsetof(EndingDrawTexturedQuadTexture, data) == 0x0C, "the slot's texture word is +0x0C");
_Static_assert(__builtin_offsetof(EndingResource, header) == 0x04, "the model file's records word is +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(EndingModelHeader, model) == 0x20, "a record's texture list is +0x20 (model_data.h)");

extern int ending_credit_entry_kinds[];
extern DrawContext ending_draw_context;
extern EndingViewState ending_camera;
extern EndingTexture ending_pictures[0x24];
extern f32 fog_near;
extern f32 fog_far;
extern void *ending_music_stream;
extern void *ending_title_archive;
extern void *ending_picture_archive;
extern EndingObject *ending_credits_task;
extern void *task_layer4;
extern s32 reset_in_progress;
extern s32 title_after_ending;

extern void camera_request_reset_and_rearm(void);
extern EndingResource *menu_load_model_with_textures(const char *name);
extern void draw_context_fill_defaults(int mode, DrawContext *record);
extern void scene_light_set_defaults(void);
extern EndingResource *model_load_register_textures(void *data);
extern void boot_store_three_words(u32 red, u32 green, u32 blue);
extern void main_mode_enter(s32 index);
extern void words_copy_block(void *destination, void *source, s32 size);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_tracked(s32 size);
extern void arena_free_all_list1(void);
extern void arena_free_all_list0_clone(void);
extern void text_reset_display_state(void);
extern s32 archive_member_size(void *archive, s32 index);
extern void *archive_member_data(void *archive, s32 index);
extern void *archive_load_whole(const char *path);
extern int flag_40f_test(int selector);
extern u8 party_work_out_vyse_title(void);
extern void *audio_stream_request_mode1_large(int type, int rate, int channels, int arg3, int arg4, int arg5, const char *path);
extern int audio_stream_always_ready(void *handle);
extern void audio_stream_start_by_handle(void *handle);
extern int sound_handle_is_playing(void *handle);
extern void sound_handle_stop_longest_fade(int mode);
extern void task_reset_with_layer_task(void);
extern void task_run_scheduler_pass(void);
extern EndingObject *task_set_task(void *owner, void (*callback)(EndingObject *obj));
extern void texture_cache_release_list(void *model, s32 mode);
extern void texture_cache_register_list(void *model);
extern void texture_cache_reset(s32 value);
extern void camera_reset_view_from_eye(void *object);
extern void camera_reset_module(void);
extern void render_camera_set_defaults(EndingViewState *state);
extern void primitive_textured_strip_2d(EndingDrawTexturedQuadVertex *vertices, u32 count, u32 flags);
extern int skies_language_japanese(void); /* skies: src/features/language/language.h */
extern void sprite_rect_draw(f32 *values, f32 depth);
extern void sprite_rect_bind_texture_and_colour(int value, u32 flags);
extern void sprite_rect_empty_stub(void);
extern void sprite_rect_begin(int value);
extern int render_texture_bind_by_key(u32 key);
extern void render_texture_select_list(void *resource);
extern void view_set_near_far(f32 first, f32 second);
extern void simple_light2_set_gains(f32 x, f32 y);
extern void simple_light2_set_direction(f32 x, f32 y, f32 z);

void ending_draw_rect_quad(void *resource, f32 x_offset, f32 y_offset, f32 depth, EndingDrawRectQuadRect *rect, u32 flags);
void ending_draw_textured_quad(EndingDrawTexturedQuadTable *table, EndingDrawTexturedQuadSize *size, u32 color, int index_wide, u32 flags, f32 x, f32 y, f32 z);
void ending_task_step(void);
void ending_credits(EndingObject *obj);
void ending_fill_credit_entries(SkiesTask *state);

/*
 * ending_pictures_clamp, ending_pictures_wrap: hold the ending's pictures at their edges while one
 * is drawn, and put the wrap back.
 *
 * Game: none, this is the port's. Retail draws these pictures with repeating textures, so where a
 *   pixel's middle isn't a texel's, an edge is mixed with the opposite edge. Above the console's size
 *   that drew dark lines on the joins of a page's six pictures and a dashed line, the top of a sheet's
 *   letters, under some names. Dolphin shows both very faintly at the console's size; the port, whose
 *   pixels fall on the texels there, neither.
 * In: ending_pictures_wrap: the two wraps ending_pictures_clamp returned.
 * Out: ending_pictures_clamp: the wraps that were set, S in the high half and T in the low.
 * Side effects: render_state_current's wraps and bound key (-1, so the next bind loads again).
 * Confirmed: on the Mac (2026-12-31), the Gordo page and the last page: both lines are gone at 2x and
 *   no pixel differs at 1x. A thin outline stays round the last page's small title strip at 2x; it is
 *   in the large picture under it.
 */
static u32 ending_pictures_clamp(void) {
    u32 before = ((u32)(u16)render_state_current.wrap_s << 16) | (u16)render_state_current.wrap_t;

    render_state_current.wrap_s = 0;
    render_state_current.wrap_t = 0;
    render_state_current.current_48 = -1;
    return before;
}

static void ending_pictures_wrap(u32 before) {
    render_state_current.wrap_s = before >> 16;
    render_state_current.wrap_t = before & 0xFFFF;
    render_state_current.current_48 = -1;
}

/* --- 0x801C8BC0: draw a quad from a rectangle record, when it is on screen --- */

void ending_draw_rect_quad(void *resource, f32 x_offset, f32 y_offset,
                 f32 depth, EndingDrawRectQuadRect *rect, u32 flags) {
    f32 values[8];
    u32 wraps;

    if (y_offset < -512.0f) {
        return;
    }
    if (y_offset > 512.0f) {
        return;
    }

    render_texture_select_list(resource);

    values[0] = rect->coords[0] + x_offset;
    values[1] = rect->coords[1] + y_offset;
    values[2] = rect->coords[2] + x_offset;
    values[3] = rect->coords[3] + y_offset;
    values[4] = rect->coords[4];
    values[5] = rect->coords[5];
    values[6] = rect->coords[6];
    values[7] = rect->coords[7];

    sprite_rect_begin(1);
    wraps = ending_pictures_clamp(); /* skies: no opposite edge above the console's size */
    sprite_rect_bind_texture_and_colour(rect->value, flags);
    sprite_rect_draw(values, depth);
    ending_pictures_wrap(wraps);
    sprite_rect_empty_stub();
}

/* --- 0x801C8CC0: draw a textured quad from an ending texture list --- */

/*
 * Departure from the decomp: the texture list (a model file's NJTL list, model_data.h) and its 12-byte name
 * records keep their retail layout, as texture_cache_register_list registers them, so the list's names
 * word, a record's cache-slot word (+0x08) and the slot's texture word (+0x0C) hold
 * guest addresses (guest.h), read through HOST(), as in sprite_draw_textured_quad; the decomp's views
 * read 8-byte pointers at host +0x00, +0x08 and +0x10 with 16-byte records. The
 * texture's first word is its cache key, a u32 that render_texture_bind_by_key takes as such.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Selects the list (render_texture_select_list), binds the indexed record's texture by its key
 * (render_texture_bind_by_key) and draws a quad of the given size, colour and depth at (x, y, z) with
 * texture coordinates (0,0)..(1,1) (primitive_textured_strip_2d).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* A texture cache slot: the texture at +0x0C, whose first word is its cache key. */

/* A 12-byte name record: the cache slot at +0x08. */

/* A texture list: the name records at +0x00. */

void ending_draw_textured_quad(EndingDrawTexturedQuadTable *table, EndingDrawTexturedQuadSize *size, u32 color,
                 int index_wide, u32 flags, f32 x, f32 y, f32 z) {
    u16 index = (u16)index_wide; /* skies: narrowed on entry, as on PowerPC */
    EndingDrawTexturedQuadVertex out[4];
    EndingDrawTexturedQuadTexture *texture;
    u32 wraps;

    texture = HOST(((EndingDrawTexturedQuadEntry *)HOST(table->entries))[index].texture);
    render_texture_select_list(table);
    wraps = ending_pictures_clamp(); /* skies: no opposite edge above the console's size */
    render_texture_bind_by_key(*(u32 *)HOST(texture->data));

    out[0].x = x;
    out[0].y = y;
    out[0].z = z;
    out[0].u = 0.0f;
    out[0].v = 0.0f;
    out[0].color = color;
    out[1].x = x;
    out[1].y = size->height + y;
    out[1].z = z;
    out[1].u = 0.0f;
    out[1].v = 1.0f;
    out[1].color = color;
    out[2].x = size->width + x;
    out[2].y = y;
    out[2].z = z;
    out[2].u = 1.0f;
    out[2].v = 0.0f;
    out[2].color = color;
    out[3].x = size->width + x;
    out[3].y = size->height + y;
    out[3].z = z;
    out[3].u = 1.0f;
    out[3].v = 1.0f;
    out[3].color = color;
    primitive_textured_strip_2d(out, 4, flags);
    ending_pictures_wrap(wraps);
}

/* --- 0x801C8DF0: the ending sequence's task step --- */

static const EndingDrawTexturedQuadSize ending_quad_corners[3] = {
    {256.0f, 256.0f},
    {128.0f, 128.0f},
    {64.0f, 64.0f},
};

static const EndingPanel ending_panel_pictures[34] = {
    {0x00, {0, 1, 3, 4}, 0, {2, 5}},
    {0x01, {0, 1, 2, 3}, 0, {2, 5}},
    {0x02, {0, 1, 2, 3}, 0, {2, 5}},
    {0x03, {0, 1, 2, 3}, 0, {2, 5}},
    {0x04, {0, 1, 2, 3}, 0, {2, 5}},
    {0x05, {0, 1, 2, 3}, 0, {2, 5}},
    {0x06, {0, 1, 2, 3}, 0, {2, 5}},
    {0x07, {0, 1, 2, 3}, 0, {2, 5}},
    {0x08, {0, 1, 2, 3}, 0, {2, 5}},
    {0x09, {0, 1, 2, 3}, 0, {2, 5}},
    {0x0A, {0, 1, 2, 3}, 0, {2, 5}},
    {0x0B, {0, 1, 2, 3}, 0, {2, 5}},
    {0x0C, {0, 1, 2, 3}, 0, {2, 5}},
    {0x0D, {0, 1, 2, 3}, 0, {2, 5}},
    {0x0E, {0, 1, 2, 3}, 0, {2, 5}},
    {0x0F, {0, 1, 2, 3}, 0, {2, 5}},
    {0x10, {0, 1, 2, 3}, 0, {2, 5}},
    {0x11, {0, 1, 2, 3}, 0, {2, 5}},
    {0x12, {0, 1, 2, 3}, 0, {2, 5}},
    {0x13, {0, 1, 2, 3}, 0, {2, 5}},
    {0x14, {0, 1, 2, 3}, 0, {2, 5}},
    {0x15, {0, 1, 2, 3}, 0, {2, 5}},
    {0x16, {0, 1, 2, 3}, 0, {2, 5}},
    {0x17, {0, 1, 2, 3}, 0, {2, 5}},
    {0x18, {0, 1, 2, 3}, 0, {2, 5}},
    {0x19, {0, 1, 2, 3}, 0, {2, 5}},
    {0x1A, {0, 1, 2, 3}, 0, {2, 5}},
    {0x1B, {0, 1, 2, 3}, 0, {2, 5}},
    {0x1C, {0, 1, 2, 3}, 0, {2, 5}},
    {0x1D, {0, 1, 2, 3}, 0, {2, 5}},
    {0x1E, {0, 1, 2, 3}, 0, {2, 5}},
    {0x1F, {0, 1, 2, 3}, 0, {2, 5}},
    {0x20, {0, 1, 2, 3}, 0, {2, 5}},
    {0x21, {0, 1, 3, 4}, 0x21, {2, 5}},
};

static const s32 ending_flag_entries[22] = {
    0x08, 0x13, 0x09, 0x14, 0x0A, 0x15, 0x0B, 0x16, 0x17, 0x0C, 0x0D,
    0x19, 0x0E, 0x18, 0x1A, 0x0F, 0x12, 0x11, 0x10, 0x1B, 0x1D, 0x1C,
};

static const EndingDrawRectQuadRect ending_layer_rects[18] = {
    {0, {0.0f, 0.0f, 256.0f, 512.0f, 0.0f, 0.0f, 0.5f, 1.0f}},
    {0, {0.0f, 0.0f, 256.0f, 512.0f, 0.5f, 0.0f, 1.0f, 1.0f}},
    {1, {0.0f, 0.0f, 256.0f, 512.0f, 0.0f, 0.0f, 0.5f, 1.0f}},
    {1, {0.0f, 0.0f, 256.0f, 512.0f, 0.5f, 0.0f, 1.0f, 1.0f}},
    {2, {0.0f, 0.0f, 256.0f, 512.0f, 0.0f, 0.0f, 0.5f, 1.0f}},
    {2, {0.0f, 0.0f, 256.0f, 512.0f, 0.5f, 0.0f, 1.0f, 1.0f}},
    {3, {0.0f, 0.0f, 256.0f, 512.0f, 0.0f, 0.0f, 0.5f, 1.0f}},
    {3, {0.0f, 0.0f, 256.0f, 512.0f, 0.5f, 0.0f, 1.0f, 1.0f}},
    {4, {0.0f, 0.0f, 256.0f, 512.0f, 0.0f, 0.0f, 0.5f, 1.0f}},
    {4, {0.0f, 0.0f, 256.0f, 512.0f, 0.5f, 0.0f, 1.0f, 1.0f}},
    {5, {0.0f, 0.0f, 256.0f, 512.0f, 0.0f, 0.0f, 0.5f, 1.0f}},
    {5, {0.0f, 0.0f, 256.0f, 512.0f, 0.5f, 0.0f, 1.0f, 1.0f}},
    {6, {0.0f, 0.0f, 256.0f, 512.0f, 0.0f, 0.0f, 0.5f, 1.0f}},
    {6, {0.0f, 0.0f, 256.0f, 512.0f, 0.5f, 0.0f, 1.0f, 1.0f}},
    {7, {0.0f, 0.0f, 256.0f, 512.0f, 0.0f, 0.0f, 0.5f, 1.0f}},
    {7, {0.0f, 0.0f, 256.0f, 512.0f, 0.5f, 0.0f, 1.0f, 1.0f}},
    {8, {0.0f, 0.0f, 256.0f, 256.0f, 0.0f, 0.0f, 1.0f, 1.0f}},
    {9, {0.0f, 0.0f, 128.0f, 128.0f, 0.0f, 0.0f, 1.0f, 1.0f}},
};

#define MODEL_TEXTURES(resource) HOST(((EndingModelHeader *)HOST((resource)->header))->model)

/*
 * Departure from the decomp: the
 * model files the ending loads (sr.mll entries, one srok.mll entry, /ending/staff.mld)
 * keep their retail layout with guest addresses (model_data.h), so their records word
 * (+0x04) and the first record's texture list (+0x20) are read through HOST(); the
 * decomp's view read 8 bytes at host +0x08 and +0x20. The table ending_pictures keeps its
 * host layout (two host pointers per slot, as ending_credits reads it).
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Phase 0 sets up the scene, the view and the render record, opens /ending/sr.mll and
 * /ending/srok.mll, loads 0x22 sr.mll entries, one random srok.mll entry and
 * /ending/staff.mld as model files into ending_pictures (registering each first record's
 * textures and keeping its texture list), and creates the ending task (ending_credits)
 * with its work block. Phase 1 waits for the task to finish; phase 2 starts the fade
 * and falls into phase 3, which releases every texture list, model file and archive.
 */

/* draw_context_fill_defaults render record */

/* render_camera_set_defaults state */

/* A model file's first record (model_data.h): the texture list at +0x20. */

/* A model file's header (model_data.h): the records at +0x04. */

/* The texture list of a model file's first record. */

static inline void *CopyArchiveEntry(void *archive, s32 index)
{
    s32 size = archive_member_size(archive, index);
    void *copy = arena_allocate_tracked(size);
    void *source = archive_member_data(archive, index);

    words_copy_block(copy, source, size);
    return copy;
}

static inline void ReleaseModel(void **model)
{
    if (*model) {
        texture_cache_release_list(*model, 1);
    }
    *model = 0;
}

static inline void ReleaseResource(EndingResource **resource)
{
    if (*resource) {
        arena_free_list0_clone(*resource);
    }
    *resource = 0;
}

/* Matching-only emission-order aid: the retail unit lays these .bss objects
 * out record, view, textures; the selector drops this helper's text. */
void *ending_task_step_state(u32 which)
{
    if (which == 0) {
        return &ending_draw_context;
    }
    if (which == 1) {
        return &ending_camera;
    }
    return ending_pictures;
}

void ending_task_step(void)
{

    if (reset_in_progress == 1) {
        main_mode_states[MAIN_MODE_ENDING] = 3;
    }

    switch (main_mode_states[MAIN_MODE_ENDING]) {
    case 0:
        camera_request_reset_and_rearm();
        arena_free_all_list0_clone();
        arena_free_all_list1();
        task_reset_with_layer_task();
        texture_cache_reset(0x400);
        camera_reset_module();
        scene_light_set_defaults();
        fog_near = -1.0f;
        fog_far = -10000.0f;
        view_set_near_far(fog_near, fog_far);
        boot_store_three_words(0xFF000000, 0xFF000000, 0xFF000000);
        render_camera_set_defaults(&ending_camera);
        camera_reset_view_from_eye(&ending_camera);
        simple_light2_set_direction(0.0f, 0.0f, 1.0f);
        simple_light2_set_gains(1.0f, 0.5f);
        draw_context_fill_defaults(1, &ending_draw_context);
        ending_draw_context.value |= 0x100;
        ending_picture_archive = archive_load_whole("/ending/sr.mll");
        ending_title_archive = archive_load_whole("/ending/srok.mll");
        {
        s32 i;
        for (i = 0; i < 0x22; i++) {
            ending_pictures[i].resource = model_load_register_textures(CopyArchiveEntry(ending_picture_archive, i));
            texture_cache_register_list(MODEL_TEXTURES(ending_pictures[i].resource));
            ending_pictures[i].table = MODEL_TEXTURES(ending_pictures[i].resource);
        }
        }
        ending_pictures[0x22].resource =
            model_load_register_textures(CopyArchiveEntry(ending_title_archive, party_work_out_vyse_title() & 0x1F));
        texture_cache_register_list(MODEL_TEXTURES(ending_pictures[0x22].resource));
        ending_pictures[0x22].table = MODEL_TEXTURES(ending_pictures[0x22].resource);
        ending_pictures[0x23].resource = menu_load_model_with_textures("/ending/staff.mld");
        texture_cache_register_list(MODEL_TEXTURES(ending_pictures[0x23].resource));
        ending_pictures[0x23].table = MODEL_TEXTURES(ending_pictures[0x23].resource);
        text_reset_display_state();
        main_mode_states[MAIN_MODE_ENDING] = 1;
        ending_credits_task = task_set_task(task_layer4, ending_credits);
        ending_credits_task->work = arena_allocate_tracked(sizeof(EndingWork));
        break;
    case 1:
        if (ending_credits_task->state == 0xFF) {
            main_mode_states[MAIN_MODE_ENDING] = 2;
        }
        task_run_scheduler_pass();
        break;
    case 2:
        main_mode_enter(3);
        main_mode_states[MAIN_MODE_ENDING] = 2;
        title_after_ending = 1;
    case 3:
        task_run_scheduler_pass();
        task_run_scheduler_pass();
        task_run_scheduler_pass();
        {
        s32 i;
        for (i = 0; i < 0x22; i++) {
            ReleaseModel(&ending_pictures[i].table);
            ReleaseResource(&ending_pictures[i].resource);
        }
        }
        ReleaseModel(&ending_pictures[0x23].table);
        ReleaseResource(&ending_pictures[0x23].resource);
        ReleaseModel(&ending_pictures[0x22].table);
        ReleaseResource(&ending_pictures[0x22].resource);
        arena_free_list0_clone(ending_picture_archive);
        ending_picture_archive = 0;
        arena_free_list0_clone(ending_title_archive);
        ending_title_archive = 0;
        arena_free_all_list0_clone();
        break;
    }
}

/* --- 0x801C9198: the credits --- */

/* Ending credits sequence (sound m04s, "/ending/*.mll" art). */

/*
 * Matching-only constant-order aid (dropped by the function selector): the unit's first
 * function, ending_task_step, uses these three pooled strings before this one.
 */
const char *ending_credits_strings(int i)
{
    if (i == 0) {
        return "/ending/sr.mll";
    }
    if (i == 1) {
        return "/ending/srok.mll";
    }
    return "/ending/staff.mld";
}

static inline u32 ending_color(f32 alpha)
{
    return ((u8)(255.0f * alpha) << 24) | 0xFFFFFF;
}

static inline void ending_draw_panel(EndingLayer *layer)
{
    f32 z;
    u32 color;
    u16 id;
    z = layer->z;
    color = ending_color(layer->alpha);
    id = layer->id;

    ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[ending_panel_pictures[id].tex].table, &ending_quad_corners[0], color,
                ending_panel_pictures[id].quad[0], 1, 0.0f, 0.0f, z);
    ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[ending_panel_pictures[id].tex].table, &ending_quad_corners[0], color,
                ending_panel_pictures[id].quad[1], 1, 256.0f, 0.0f, 0.0001f + z);
    ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[ending_panel_pictures[id].tex].table, &ending_quad_corners[0], color,
                ending_panel_pictures[id].quad[2], 1, 0.0f, 256.0f, 0.0002f + z);
    ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[ending_panel_pictures[id].tex].table, &ending_quad_corners[0], color,
                ending_panel_pictures[id].quad[3], 1, 256.0f, 256.0f, 0.0003f + z);
    ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[ending_panel_pictures[id].tex2].table, &ending_quad_corners[0], color,
                ending_panel_pictures[id].quad2[0], 1, 512.0f, 0.0f, 0.0004f + z);
    ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[ending_panel_pictures[id].tex2].table, &ending_quad_corners[0], color,
                ending_panel_pictures[id].quad2[1], 1, 512.0f, 256.0f, 0.0005f + z);
}

/*
 * ending_draw_japanese_verse: draw one of the closing verses from the Japanese pictures.
 *
 * Game: the last page's three verses are cut differently in the Japanese sr.mll: the first and
 *   the third are three 128x128 images each (6 to 8 and 11 to 13 of the last entry), the second
 *   two 256x256 ones (9 and 10), where the US and European files have two 256x256 images a verse,
 *   6 to 11. The Japanese executable draws them so, 128 (or 256) apart, the third verse's last
 *   image at 254, and without the 20 pixels the others add to y (its 0x801CA3C0 to 0x801CA750,
 *   the counterpart of the US 0x801CA2D0 to 0x801CA5DC; decision 0048).
 * In: layer: the verse (id 0 to 2), its place, depth and opacity.
 * Out: none.
 * Side effects: draws.
 * Confirmed: read from the Japanese executable; seen in the port's ending in Japanese
 *   (2026-12-14), not compared with Dolphin.
 */
static void ending_draw_japanese_verse(EndingLayer *layer)
{
    static const struct {
        u16 size, first, count;
        f32 x[3];
    } verses[3] = {
        {1, 6, 3, {0.0f, 128.0f, 256.0f}},
        {0, 9, 2, {0.0f, 256.0f}},
        {1, 11, 3, {0.0f, 128.0f, 254.0f}},
    };
    u16 id = layer->id;
    u32 color = ending_color(layer->alpha);
    int i;

    if (id >= 3) {
        return;
    }
    for (i = 0; i < verses[id].count; i++) {
        ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x21].table,
                    &ending_quad_corners[verses[id].size], color, verses[id].first + i, 1, verses[id].x[i] + layer->x, layer->y,
                    0.001f * (f32)i + layer->z);
    }
}

void ending_credits(EndingObject *obj)
{
    f32 x;
    f32 y;
    f32 z;
    int i;
    u32 color;
    const EndingDrawRectQuadRect *rect;

    if (obj->work->active != 0) {
        obj->work->frames++;
    }
    if (0.0f != obj->work->speed) {
        obj->work->moving++;
    }

    switch (obj->state) {
    case 0:
    case 0xFE:
        sound_handle_stop_longest_fade(1);
        ending_music_stream = audio_stream_request_mode1_large(1, 0xAC44, 2, 0, 0, 0, "/sound/m04s.p16");
        obj->state = 1;
        obj->work->frames = 0;
        break;
    case 1:
        if (audio_stream_always_ready(ending_music_stream) == 1) {
            obj->state = 2;
            ending_fill_credit_entries(obj);
            obj->work->unk08 = 0;
            obj->work->unk00 = 0;
            obj->work->layers[5].z = 0.1f;
            obj->work->layers[5].id = 0;
            obj->work->layers[5].alpha = 0.0f;
            obj->work->layers[5].x = 352.0f;
            obj->work->layers[5].y = 32.0f;
            obj->work->layers[6].z = 0.15f;
            obj->work->layers[6].id = 0x10;
            obj->work->layers[6].alpha = 0.0f;
            obj->work->layers[6].x = 352.0f;
            obj->work->layers[6].y = -7512.0f;
            obj->work->layers[2].z = 0.03f;
            obj->work->layers[2].id = 0;
            obj->work->layers[2].alpha = 0.0f;
            obj->work->layers[2].x = 0.0f;
            obj->work->layers[2].y = 0.0f;
            obj->work->layers[3].z = 0.04f;
            obj->work->layers[3].id = 0;
            obj->work->layers[3].alpha = 0.0f;
            obj->work->layers[3].x = 0.0f;
            obj->work->layers[3].y = 0.0f;
            obj->work->layers[4].z = 0.05f;
            obj->work->layers[4].id = 0;
            obj->work->layers[4].alpha = 0.0f;
            obj->work->layers[4].x = 0.0f;
            obj->work->layers[4].y = 0.0f;
            obj->work->layers[0].z = 0.06f;
            obj->work->layers[0].sub = 0;
            obj->work->layers[0].id = obj->work->table[obj->work->layers[0].sub];
            obj->work->layers[0].alpha = 0.0f;
            obj->work->layers[0].x = 0.0f;
            obj->work->layers[0].y = 0.0f;
            obj->work->layers[1].z = 0.07f;
            obj->work->layers[1].sub = 1;
            obj->work->layers[1].id = obj->work->table[obj->work->layers[1].sub];
            obj->work->layers[1].alpha = 0.0f;
            obj->work->layers[1].x = 0.0f;
            obj->work->layers[1].y = 0.0f;
            obj->work->frames = 0;
            obj->work->active = 1;
            obj->work->moving = 0;
            obj->work->speed = 1.0f;
        }
        break;
    case 2:
        obj->work->layers[0].alpha += 0.016666668f;
        obj->work->layers[5].alpha = obj->work->layers[6].alpha = obj->work->layers[0].alpha;
        if (obj->work->layers[0].alpha >= 1.0f) {
            obj->work->layers[0].alpha = 1.0f;
            obj->work->layers[6].alpha = 1.0f;
            obj->work->layers[5].alpha = 1.0f;
            obj->state = 3;
            obj->work->timer = 0xC5;
            audio_stream_start_by_handle(ending_music_stream);
        }
        break;
    case 3:
        if (--obj->work->timer == 0) {
            if (obj->work->layers[1].sub == 0x21) {
                obj->state = 6;
            } else if (0.0f == obj->work->layers[1].alpha) {
                obj->state = 4;
            } else {
                obj->state = 5;
            }
        }
        break;
    case 4:
        if ((obj->work->layers[1].alpha += 0.023f) >= 1.0f) {
            obj->work->layers[1].alpha = 1.0f;
            obj->state = 3;
            obj->work->timer = 0xC5;
            obj->work->layers[0].sub += 2;
            obj->work->layers[0].id = obj->work->table[obj->work->layers[0].sub];
            if (obj->work->layers[0].sub == 0x22) {
                obj->work->layers[0].id = 0;
            }
        }
        break;
    case 5:
        if ((obj->work->layers[1].alpha -= 0.023f) <= 0.0f) {
            obj->work->layers[1].alpha = 0.0f;
            obj->state = 3;
            obj->work->timer = 0xC5;
            obj->work->layers[1].sub += 2;
            obj->work->layers[1].id = obj->work->table[obj->work->layers[1].sub];
            if (obj->work->layers[1].sub == 0x23) {
                obj->work->layers[1].id = 0;
            }
        }
        break;
    case 6:
        obj->work->layers[0].alpha -= 0.01f;
        obj->work->layers[5].alpha = obj->work->layers[6].alpha = obj->work->layers[0].alpha;
        if (obj->work->layers[0].alpha <= 0.0f) {
            obj->state = 7;
            obj->work->layers[0].z = 0.001f;
            obj->work->layers[0].id = 0x21;
            obj->work->layers[0].alpha = 0.0f;
            obj->work->layers[0].x = 0.0f;
            obj->work->layers[0].y = 0.0f;
            obj->work->layers[2].z = 0.003f;
            obj->work->layers[2].id = 0;
            obj->work->layers[2].alpha = 0.0f;
            obj->work->layers[2].x = 48.0f;
            obj->work->layers[2].y = 235.0f;
            obj->work->layers[3].z = 0.003f;
            obj->work->layers[3].id = 1;
            obj->work->layers[3].alpha = 0.0f;
            obj->work->layers[3].x = 48.0f;
            obj->work->layers[3].y = 235.0f;
            obj->work->layers[4].z = 0.004f;
            obj->work->layers[4].id = 1;
            obj->work->layers[4].alpha = 0.0f;
            obj->work->layers[4].x = 48.0f;
            obj->work->layers[4].y = 235.0f;
            obj->work->layers[1].z = 0.002f;
            obj->work->layers[1].id = 0x11;
            obj->work->layers[1].alpha = 0.0f;
            obj->work->layers[1].x = 256.0f;
            obj->work->layers[1].y = 176.0f;
        }
        break;
    case 7:
        if ((obj->work->layers[0].alpha += 0.01f) >= 1.0f) {
            obj->state = 8;
            obj->work->layers[0].alpha = 1.0f;
            obj->work->timer = 0x10E;
        }
        obj->work->layers[2].alpha = obj->work->layers[4].alpha = obj->work->layers[0].alpha;
        break;
    case 8:
        if (obj->work->timer != 0) {
            obj->work->timer--;
        } else {
            obj->work->layers[2].alpha -= 0.01f;
            obj->work->layers[3].alpha += 0.01f;
            if (obj->work->layers[2].alpha <= 0.0f) {
                obj->state = 9;
                obj->work->layers[2].id = 2;
                obj->work->layers[2].alpha = 0.0f;
                obj->work->layers[3].alpha = 1.0f;
                obj->work->timer = 0x10E;
            }
        }
        break;
    case 9:
        if (obj->work->timer != 0) {
            obj->work->timer--;
        } else {
            obj->work->layers[3].alpha -= 0.01f;
            obj->work->layers[2].alpha += 0.01f;
            if (obj->work->layers[3].alpha <= 0.0f) {
                obj->state = 10;
                obj->work->layers[2].alpha = 1.0f;
                obj->work->layers[3].alpha = 0.0f;
                obj->work->timer = 0x168;
            }
        }
        break;
    case 10:
        if (obj->work->timer != 0) {
            obj->work->timer--;
        } else {
            obj->work->layers[0].alpha -= 0.006666667f;
            obj->work->layers[2].alpha = obj->work->layers[4].alpha = obj->work->layers[0].alpha;
            if (obj->work->layers[0].alpha <= 0.0f) {
                obj->work->layers[0].alpha = 0.0f;
                obj->state = 11;
                obj->work->layers[2].alpha = obj->work->layers[4].alpha = obj->work->layers[0].alpha;
            }
        }
        break;
    case 11:
        if ((obj->work->layers[1].alpha += 0.01f) >= 1.0f) {
            obj->work->layers[1].alpha = 1.0f;
            obj->state = 12;
            obj->work->timer = 0x96;
        }
        break;
    case 12:
        if (sound_handle_is_playing(ending_music_stream) == 0 && obj->work->timer-- == 0) {
            obj->state = 13;
            obj->work->active = 0;
        }
        break;
    case 13:
        if ((obj->work->layers[1].alpha -= 0.005f) <= 0.0f) {
            obj->state = 14;
        }
        break;
    case 14:
        obj->state = 0xFF;
        /* fallthrough */
    case 0xFF:
        obj->flags |= 0x40;
        return;
    case 15:
        if (pad_record_table[0]->pressed & 0x100) {
            obj->state = 0;
        }
        break;
    }

    switch (obj->state) {
    case 2:
    case 3:
    case 4:
    case 5:
        if (0.0f != obj->work->speed) {
            if (obj->work->layers[5].y <= 8100.0f) {
                obj->work->layers[5].y += obj->work->speed;
            } else {
                obj->work->speed = 0.0f;
            }
            if (obj->work->layers[6].y <= 336.0f) {
                obj->work->layers[6].y += obj->work->speed;
            }
        }
        /* fallthrough */
    case 6:
        ending_draw_panel(&obj->work->layers[0]);
        ending_draw_panel(&obj->work->layers[1]);
        if (obj->work->layers[1].id == 1) {
            ending_draw_panel(&obj->work->layers[0]);
        }
        rect = ending_layer_rects;
        y = 512.0f - obj->work->layers[5].y;
        color = ((u8)(255.0f * obj->work->layers[5].alpha) << 24) | 0xFFFFFF;
        z = obj->work->layers[5].z;
        x = obj->work->layers[5].x;
        for (i = 0; i < 15; i++) {
            ending_draw_rect_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x23].table, x, y, z, rect, color);
            y += 512.0f;
            rect++;
        }
        if (obj->work->layers[6].id >= 0) {
            ending_draw_rect_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x23].table, obj->work->layers[6].x,
                        512.0f - obj->work->layers[6].y, obj->work->layers[6].z,
                        &ending_layer_rects[(u16)obj->work->layers[6].id],
                        ending_color(obj->work->layers[6].alpha));
        }
        break;
    case 7:
    case 8:
    case 9:
    case 10: {
        f32 pz;
        f32 qz;
        f32 x1;
        f32 z1;
        f32 x2;
        f32 z2;
        f32 y;
        u32 pcolor;
        u32 qcolor;
        u32 color;
        u16 id;

        pz = obj->work->layers[0].z;
        pcolor = ending_color(obj->work->layers[0].alpha);
        id = obj->work->layers[0].id;
        ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[ending_panel_pictures[id].tex].table, &ending_quad_corners[0], pcolor,
                    ending_panel_pictures[id].quad[0], 1, 0.0f, 0.0f, pz);
        ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[ending_panel_pictures[id].tex].table, &ending_quad_corners[0], pcolor,
                    ending_panel_pictures[id].quad[1], 1, 256.0f, 0.0f, 0.0001f + pz);
        ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[ending_panel_pictures[id].tex].table, &ending_quad_corners[0], pcolor,
                    ending_panel_pictures[id].quad[2], 1, 0.0f, 256.0f, 0.0002f + pz);
        ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[ending_panel_pictures[id].tex].table, &ending_quad_corners[0], pcolor,
                    ending_panel_pictures[id].quad[3], 1, 256.0f, 256.0f, 0.0003f + pz);
        ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[ending_panel_pictures[id].tex2].table, &ending_quad_corners[0], pcolor,
                    ending_panel_pictures[id].quad2[0], 1, 512.0f, 0.0f, 0.0004f + pz);
        ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[ending_panel_pictures[id].tex2].table, &ending_quad_corners[0], pcolor,
                    ending_panel_pictures[id].quad2[1], 1, 512.0f, 256.0f, 0.0005f + pz);
        qz = obj->work->layers[4].z;
        qcolor = ending_color(obj->work->layers[4].alpha);
        ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x22].table, &ending_quad_corners[2], qcolor, 0, 1,
                    32.0f, 32.0f, qz);
        ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x22].table, &ending_quad_corners[2], qcolor, 1, 1,
                    96.0f, 32.0f, 0.001f + qz);
        ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x22].table, &ending_quad_corners[2], qcolor, 2, 1,
                    160.0f, 32.0f, 0.002f + qz);
        ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x22].table, &ending_quad_corners[2], qcolor, 3, 1,
                    224.0f, 32.0f, 0.003f + qz);
        if (skies_language_japanese()) { /* skies: language, the Japanese pictures' own cut */
            ending_draw_japanese_verse(&obj->work->layers[3]);
            ending_draw_japanese_verse(&obj->work->layers[2]);
            break;
        }
        z1 = obj->work->layers[3].z;
        color = ending_color(obj->work->layers[3].alpha);
        id = obj->work->layers[3].id;
        y = obj->work->layers[3].y;
        x1 = obj->work->layers[3].x;
        switch (id) {
        case 0: {
            f32 top = 20.0f + y;
            ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x21].table, &ending_quad_corners[0], color, 6, 1, x1, top, z1);
            ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x21].table, &ending_quad_corners[0], color, 7, 1,
                        256.0f + x1, top, 0.001f + z1);
            break;
        }
        case 1: {
            f32 top = 20.0f + y;
            ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x21].table, &ending_quad_corners[0], color, 8, 1, x1, top, z1);
            ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x21].table, &ending_quad_corners[0], color, 9, 1,
                        256.0f + x1, top, 0.001f + z1);
            break;
        }
        case 2: {
            f32 top = 20.0f + y;
            ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x21].table, &ending_quad_corners[0], color, 10, 1, x1, top, z1);
            ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x21].table, &ending_quad_corners[0], color, 11, 1,
                        256.0f + x1, top, 0.001f + z1);
            break;
        }
        }
        z2 = obj->work->layers[2].z;
        color = ending_color(obj->work->layers[2].alpha);
        id = obj->work->layers[2].id;
        y = obj->work->layers[2].y;
        x2 = obj->work->layers[2].x;
        switch (id) {
        case 0: {
            f32 top = 20.0f + y;
            ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x21].table, &ending_quad_corners[0], color, 6, 1, x2, top, z2);
            ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x21].table, &ending_quad_corners[0], color, 7, 1,
                        256.0f + x2, top, 0.001f + z2);
            break;
        }
        case 1: {
            f32 top = 20.0f + y;
            ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x21].table, &ending_quad_corners[0], color, 8, 1, x2, top, z2);
            ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x21].table, &ending_quad_corners[0], color, 9, 1,
                        256.0f + x2, top, 0.001f + z2);
            break;
        }
        case 2: {
            f32 top = 20.0f + y;
            ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x21].table, &ending_quad_corners[0], color, 10, 1, x2, top, z2);
            ending_draw_textured_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x21].table, &ending_quad_corners[0], color, 11, 1,
                        256.0f + x2, top, 0.001f + z2);
            break;
        }
        }
        break;
    }
    case 11:
    case 12:
    case 13:
        ending_draw_rect_quad(((EndingCreditsEndingTexture *)&ending_pictures)[0x23].table, obj->work->layers[1].x, obj->work->layers[1].y,
                    obj->work->layers[1].z, &ending_layer_rects[(u16)obj->work->layers[1].id],
                    ending_color(obj->work->layers[1].alpha));
        break;
    }
}

/* --- 0x801CA66C: fill the credits' entry list from the game flags --- */

void ending_fill_credit_entries(SkiesTask *state)
{
    int i;
    int offset;
    int j;

    for (i = 0; i < 0x21; i++) {
        ((int *)TASK_SLOT0(state))[i + 8] = i;
    }
    for (; i < 0x24; i++) {
        ((int *)TASK_SLOT0(state))[i + 8] = 0;
    }
    j = 0;
    offset = 0x20;
    for (; j < 0x16; offset += 4, j++) {
        if (flag_40f_test((s8)j) != 0) {
            *(int *)((char *)((int *)TASK_SLOT0(state)) + offset + 0x20) = ending_credit_entry_kinds[j];
        } else {
            *(int *)((char *)((int *)TASK_SLOT0(state)) + offset + 0x20) = 0;
        }
    }
}
