/*
 * mural_screen: the mural (record) screen.
 */

#include "menu_payload.h"
#include "guest.h"
#include "menu_page.h"
#include "pad_record.h"
#include "discovery_archive.h"

typedef signed char s8;

typedef signed short s16;
typedef signed int s32;
typedef unsigned char u8;
typedef unsigned int u32;
typedef float f32;

typedef struct MuralScreenRunHeader {
    u8 pad_00[0x20];
    GuestPtr model_20; /* texture list */
} MuralScreenRunHeader;

typedef struct MuralScreenRunResource {
    u8 pad_00[4];
    GuestPtr header_04; /* MuralScreenRunHeader * */
} MuralScreenRunResource;

typedef struct MuralScreenReleaseResourcesInner {
    char pad_0[0x20];
    GuestPtr field_20; /* texture list */
} MuralScreenReleaseResourcesInner;

typedef struct MuralScreenReleaseResourcesOuter {
    char pad_0[4];
    GuestPtr field_4; /* MuralScreenReleaseResourcesInner * */
} MuralScreenReleaseResourcesOuter;

typedef struct MuralScreenDrawHeaderRecord {
    char pad_00[0x14];
    f32 x_14;
} MuralScreenDrawHeaderRecord;

typedef struct MuralScreenDrawHeaderTexture {
    char pad_00[0x20];
    GuestPtr data_20; /* texture list */
} MuralScreenDrawHeaderTexture;

typedef struct MuralScreenDrawHeaderOwner {
    char pad_00[4];
    GuestPtr texture_04; /* MuralScreenDrawHeaderTexture * */
} MuralScreenDrawHeaderOwner;

typedef struct MuralScreenLoadArchiveResourceOwner {
    char pad_00[0x20];
    GuestPtr model_20; /* texture list */
} MuralScreenLoadArchiveResourceOwner;

typedef struct MuralScreenLoadArchiveResource {
    char pad_00[4];
    GuestPtr owner_04; /* MuralScreenLoadArchiveResourceOwner * */
} MuralScreenLoadArchiveResource;

_Static_assert(__builtin_offsetof(MuralScreenRunHeader, model_20) == 0x20, "texture list at record +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(MuralScreenRunResource, header_04) == 0x04, "records word at file +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(MuralScreenReleaseResourcesInner, field_20) == 0x20, "texture list at record +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(MuralScreenReleaseResourcesOuter, field_4) == 0x04, "records word at file +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(MuralScreenDrawHeaderTexture, data_20) == 0x20, "texture list at record +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(MuralScreenDrawHeaderOwner, texture_04) == 0x04, "records word at file +0x04 (model_data.h)");
_Static_assert(__builtin_offsetof(MuralScreenLoadArchiveResourceOwner, model_20) == 0x20, "texture list at record +0x20 (model_data.h)");
_Static_assert(__builtin_offsetof(MuralScreenLoadArchiveResource, owner_04) == 0x04, "records word at file +0x04 (model_data.h)");

extern const s32 mural_header_textured_flags[11];
extern const s32 mural_header_sprite_ids[];
extern const char mural_picture_path_format[];
extern char mural_screen_load_archive_path[];
extern u8 script_byte_variables[];
extern u8 event_flag_bits[];
extern MuralScreenRunResource *mural_picture;
extern s16 mural_picture_x;
extern s16 mural_index;
extern void *mural_sprites2;
extern void *mural_sprites;
extern void *mural_archive;
extern MuralScreenReleaseResourcesOuter *mural_sprite_model;
extern u8 *field_menu_root;
extern u32 field_menu_screen;
extern void *menu_pad_index;

extern void screen_rectangle_draw_textured(s16 x0, s16 y0, s16 x1, s16 y1, void *texture, s16 frame, f32 opacity, f32 depth);
extern void field_menu_release_node_boxes(void);
extern s32 field_menu_any_node_box_busy(void);
extern void field_menu_select_screen_record(s32 value);
extern void shop_panel_draw_indexed_variant(s16 x, s16 y, s16 index);
extern void wanted_list_draw_poster_text(s16 x, s16 y, int x1, int y1, s16 index);
extern void shop_set_entry_texture_record(void *record, s32 kind);
extern s32 menu_input_fires(void *table, s32 value);
extern void panel_record_set_animation_state(PanelRecord *record, int state, unsigned short delay);
extern void panel_record_start_two_axis(PanelRecord *record, int duration, int sound, float target_x, float target_y);
extern void sprite_group_draw_quads_state_default(void *record, void *state_flags, void *mode, void *flags, f32 value0, f32 value1, f32 value2, f32 value3);
extern void sprite_group_emit_to_ring_state2(void *group, u32 state_flags, u32 state_mode, f32 scale_x, f32 scale_y, f32 depth, f32 angle, f32 rgb, f32 alpha, void *draw_arg);
extern void *sprite_file_find_group(void *table, u32 index);
extern void sprite_file_release_table(void *state);
extern void sprite_file_index(void *resource, void *file);
extern MuralScreenLoadArchiveResource *model_load_register_textures(void *resource);
extern MuralScreenRunResource *model_load_with_textures(char *path);
extern void words_copy_block(void *dst, void *src, s32 size);
extern DiscoveryArchive *arena_allocate_or_move_list0(DiscoveryArchive *archive, s32 size);
extern void arena_free_list0_clone(void *resource);
extern void *arena_allocate_tracked(s32 size);
extern void text_style_set_depth(f32 scale);
extern f32 text_style_get_depth(void);
extern void text_style_set_colour(s32 color);
extern void text_colour_stack_pop(s32 mode);
extern void text_colour_stack_push(void);
extern s32 archive_total_size(DiscoveryArchive *archive);
extern s32 archive_member_size(DiscoveryArchive *archive, s32 index);
extern void *archive_member_data(DiscoveryArchive *archive, s32 index);
extern DiscoveryArchive *archive_load_whole(char *path);
extern void sound_effect_play(s32 first, s32 second, s32 third);
extern void texture_cache_release_list(void *model, s32 mode);
extern void texture_cache_register_list(void *model);
extern s32 fn_8025CB24(char *destination, const char *format, ...);
extern char *fn_8025F0B0(char *destination, const char *source);

s32 mural_screen_run(void);
void mural_screen_place_rows(void);
void mural_screen_release_resources(void);
void mural_screen_draw_header(int x_offset_wide, s32 member, s32 mode);
void mural_screen_load_archive(void);

/* --- 0x80185C00: mural/record screen state machine --- */

#define MODEL(resource) HOST(((MuralScreenRunHeader *)HOST((resource)->header_04))->model_20)

/*
 * Departure from the decomp: the model
 * file model_load_with_textures loads keeps its retail layout with guest addresses (model_data.h), so
 * its records word (+0x04) and the first record's texture list (+0x20) are read through
 * HOST(), as src/game/battle/fn_8000AA58.c reads them; the decomp's 8-byte pointers read the
 * records word at host +0x08 and the list at +0x20 as 8 bytes. The screen table
 * menu_screen_table keeps its retail layout (menu_payload.h): this unit reads only its state
 * words +0x2FC/+0x340, in place.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008 and Decision 0012.
 *
 * Counts which of the eight story flags 0xAC8..0xACF are set, remembering the first, and
 * steps the screen state at table +0x340: 0 opens (loads the first set entry's model,
 * slide offset 0x280); 2 slides the panel in; 3 shows the entries and handles input
 * (0x200 closes, 0x40/0x20 page when more than one entry exists); 0x18 and 0x12 slide
 * out and unload; 0x13 waits for the close; 0x14/0x15 slide out to the previous/next set
 * entry and 0x16/0x17 reload and slide it in. Returns 0.
 */

__declspec(section ".sdata2") extern char mural_picture_early_suffix[];
__declspec(section ".sdata2") extern char mural_picture_full_suffix[];

static inline u8 mural_screen_run_flag(u32 *table, u32 bit)
{
    return (table[bit >> 5] & (1U << (bit & 0x1F))) != 0;
}

/* Retail materialises the bit test (neg/or/srwi.) before the loop test with the
 * and result in a scratch temp (r3): a boolean expression normalised again
 * through a variable, as the head loop's unrolled `set = flag; if (set)`. */
static inline s32 mural_screen_run_flag_set(u32 *table, u32 bit)
{
    s32 set;

    set = (table[bit >> 5] & (1U << (bit & 0x1F))) != 0;
    set = set != 0;
    return set;
}

static inline void mural_screen_run_load(char *path)
{
    fn_8025CB24(path, mural_picture_path_format, mural_index + 1);
    if ((s8)script_byte_variables[0x64 + mural_index] < 3) {
        fn_8025F0B0(path, mural_picture_early_suffix);
    } else {
        fn_8025F0B0(path, mural_picture_full_suffix);
    }
    mural_picture = model_load_with_textures(path);
    texture_cache_register_list(MODEL(mural_picture));
}

static inline void mural_screen_run_unload(void)
{
    texture_cache_release_list(MODEL(mural_picture), 1);
    arena_free_list0_clone(mural_picture);
    mural_picture = 0;
}

s32 mural_screen_run(void)
{
    char path[0x28];
    s32 i;
    s32 count;
    s32 first;
    u32 flags;
    u8 set;

    first = 0;
    count = 0;
    for (i = 0; i < 8; i++) {
        set = mural_screen_run_flag((u32 *)event_flag_bits, i + 0xAC8);
        if (set) {
            if (first == 0) {
                first = i + 1;
            }
            count++;
        }
    }

    switch (*(u32 *)(MENU_BYTES + 0x340)) {
    case 0:
        *(u32 *)(MENU_BYTES + 0x340) = 2;
        mural_screen_load_archive();
        mural_picture_x = 0x280;
        mural_index = first - 1;
        mural_screen_run_load(path);
        sound_effect_play(2, 1, 4);
        break;
    case 2:
        mural_screen_draw_header(mural_picture_x, mural_index, 0);
        mural_picture_x -= 0x60;
        if (mural_picture_x <= 0) {
            mural_picture_x = 0;
            *(u32 *)(MENU_BYTES + 0x340) = 3;
        }
        break;
    case 3:
        mural_screen_draw_header(mural_picture_x, mural_index, count);
        flags = pad_record_table[0]->pressed;
        if (flags & 0x200) {
            *(u32 *)(MENU_BYTES + 0x340) = 0x18;
            sound_effect_play(2, 1, 4);
        } else if ((flags & 0x40) && count > 1) {
            *(u32 *)(MENU_BYTES + 0x340) = 0x14;
            mural_picture_x = 0;
            sound_effect_play(2, 1, 4);
        } else if ((flags & 0x20) && count > 1) {
            *(u32 *)(MENU_BYTES + 0x340) = 0x15;
            mural_picture_x = 0;
            sound_effect_play(2, 1, 4);
        }
        break;
    case 0x18:
        mural_screen_draw_header(mural_picture_x, mural_index, 0);
        mural_screen_place_rows();
        *(u32 *)(MENU_BYTES + 0x340) = 0x12;
        break;
    case 0x12:
        mural_screen_draw_header(mural_picture_x, mural_index, 0);
        mural_picture_x += 0x60;
        if (mural_picture_x >= 0x280) {
            mural_picture_x = 0;
            *(u32 *)(MENU_BYTES + 0x340) = 0x13;
            mural_screen_run_unload();
            mural_screen_release_resources();
        }
        break;
    case 0x13:
        if (field_menu_any_node_box_busy() == 0) {
            *(u32 *)(MENU_BYTES + 0x2FC) = 0;
            field_menu_screen = 2;
            field_menu_select_screen_record(2);
        } else if (menu_input_fires(menu_pad_index, 2) != 0 ||
                   menu_input_fires(menu_pad_index, 1) != 0) {
            field_menu_release_node_boxes();
            *(u32 *)(MENU_BYTES + 0x2FC) = 0;
            field_menu_screen = 2;
            field_menu_select_screen_record(2);
        }
        break;
    case 0x14:
        mural_picture_x += 0x60;
        mural_screen_draw_header(mural_picture_x, mural_index, 0);
        if (mural_picture_x >= 0x2E0) {
            mural_picture_x = 0x280;
            do {
                mural_index--;
                if (mural_index < 0) {
                    mural_index = 7;
                }
            } while (!mural_screen_run_flag_set((u32 *)event_flag_bits, mural_index + 0xAC8));
            *(u32 *)(MENU_BYTES + 0x340) = 0x16;
        }
        break;
    case 0x15:
        mural_picture_x += 0x60;
        mural_screen_draw_header(mural_picture_x, mural_index, 0);
        if (mural_picture_x >= 0x2E0) {
            mural_picture_x = 0x280;
            do {
                mural_index++;
                if (mural_index > 7) {
                    mural_index = 0;
                }
            } while (!mural_screen_run_flag_set((u32 *)event_flag_bits, mural_index + 0xAC8));
            *(u32 *)(MENU_BYTES + 0x340) = 0x16;
        }
        break;
    case 0x16:
        mural_screen_run_unload();
        mural_screen_run_load(path);
        *(u32 *)(MENU_BYTES + 0x340) = 0x17;
        sound_effect_play(2, 1, 4);
    case 0x17:
        mural_screen_draw_header(mural_picture_x, mural_index, 0);
        mural_picture_x -= 0x60;
        if (mural_picture_x <= 0) {
            mural_picture_x = 0;
            *(u32 *)(MENU_BYTES + 0x340) = 3;
        }
        break;
    }
    return 0;
}

/* --- 0x801861F8: place the header, the two choice rows and the footer --- */

/*
 * Departure from the decomp: the screen table menu_screen_table keeps its retail layout (menu_payload.h),
 * so the nodes it indexes by retail word (0x20, 0x8D + i, 0x64) are guest addresses,
 * read through HOST() (the pointer-array view read 8-byte words at host +8k); a node
 * and the menu root field_menu_root are host tasks (task.h), whose slot 0 (the payload;
 * the root's state holder) is at host +0x28, not raw +0x24.
 * Port rule: preserve retail ABI and data assumptions;
 * Decision 0008, Decision 0009 (task header) and Decision 0012.
 *
 * Places the payload records (+8) of words 0x20, 0x8D..0x8E and 0x64 through
 * panel_record_start_two_axis and panel_record_set_animation_state; of the two entries the selected one (the state's +0x04)
 * gets marker 0x0A with its zero-based index, the other 0x0F with its one-based index.
 */

void mural_screen_place_rows(void)
{
    int i;
    MenuPageRecord *state;
    PanelRecord *record;
    float value;

    state = MENU_PAGE();

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x20)))->panel;
    panel_record_start_two_axis(record, 6, -1, -348.0f, 61.0f);
    panel_record_set_animation_state(record, 0xF, 0);

    for (i = 0; i < 2; i++) {
        record = &MENU_PAYLOAD(HOST(MENU_WORD(0x8D + i)))->panel;
        value = (float)(((i + 1) << 6) + 0x3D);
        panel_record_start_two_axis(record, 6, 5, -348.0f, value);
        if (state->lists[0].selected == i) {
            panel_record_set_animation_state(record, 0xA, (unsigned short)i);
        } else {
            panel_record_set_animation_state(record, 0xF, (unsigned short)(i + 1));
        }
    }

    record = &MENU_PAYLOAD(HOST(MENU_WORD(0x64)))->panel;
    panel_record_start_two_axis(record, 6, -1, 632.0f, 480.0f);
    panel_record_set_animation_state(record, 0xF, 0);
}

/* --- 0x80186348: release the mural screen's resources --- */

/*
 * Departure from the decomp: the
 * model file in mural_sprite_model (mural_screen_load_archive) keeps its retail layout with guest addresses
 * (model_data.h), so its records word (+0x04) and the first record's texture list (+0x20)
 * are read through HOST(), as src/game/battle/fn_8000AA58.c reads them; the decomp's 8-byte
 * pointers read the records word at host +0x08 and the list as 8 bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Releases and frees the two sprite resources (sprite_file_release_table, arena_free_list0_clone), shuts the
 * model's textures down (texture_cache_release_list) and frees it, then frees the archive, clearing
 * each global.
 */

void mural_screen_release_resources(void) {
    if (mural_sprites != 0) {
        sprite_file_release_table(mural_sprites);
        arena_free_list0_clone(mural_sprites);
        mural_sprites = 0;
    }

    if (mural_sprites2 != 0) {
        sprite_file_release_table(mural_sprites2);
        arena_free_list0_clone(mural_sprites2);
        mural_sprites2 = 0;
    }

    if (mural_sprite_model != 0) {
        texture_cache_release_list(HOST(((MuralScreenReleaseResourcesInner *)HOST(mural_sprite_model->field_4))->field_20), 0);
        arena_free_list0_clone(mural_sprite_model);
        mural_sprite_model = 0;
    }

    if (mural_archive != 0) {
        arena_free_list0_clone(mural_archive);
        mural_archive = 0;
    }
}

/* --- 0x801863E8: draw the mural screen's header resources --- */

#define TEXTURES(owner) HOST(((MuralScreenDrawHeaderTexture *)HOST((owner)->texture_04))->data_20)

/*
 * Departure from the decomp: the
 * model files in mural_sprite_model (mural_screen_load_archive) and mural_picture (mural_screen_run) keeps its
 * retail layout with guest addresses (model_data.h), so its records word (+0x04) and the
 * first record's texture list (+0x20) are read through HOST(), as src/game/battle/fn_8000AA58.c
 * reads them; the decomp's 8-byte pointers read the records word at host +0x08 and the
 * list as 8 bytes.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Draws the six header resources (mural_header_sprite_ids ids in mural_sprites) shifted by x_offset,
 * the textured ones with mural_sprite_model's texture list and plain ones hidden for ids 9/10
 * when mode <= 1, then the member labels (shop_panel_draw_indexed_variant, wanted_list_draw_poster_text) and the record picture
 * from mural_picture's texture list (screen_rectangle_draw_textured).
 *
 * Its 8- and 16-bit parameters are taken as int and narrowed on entry, as the PowerPC
 * callee did (Port rule: preserve retail ABI and data assumptions; Decision 0013).
 */

/* Draws the six header resources shifted by x_offset, then the member labels. Resources whose
 * `textured` entry is set use the custom texture draw; plain ones are hidden for ids 9/10 when
 * mode <= 1. */
void mural_screen_draw_header(int x_offset_wide, s32 member, s32 mode)
{
    s16 x_offset = (s16)x_offset_wide; /* skies: narrowed on entry, as on PowerPC */
    s16 offset;
    s32 ids[6];
    s32 textured[11];
    f32 depth;
    f32 saved;
    MuralScreenDrawHeaderRecord *record;
    s32 i;

    offset = x_offset;
    textured[0] = mural_header_textured_flags[0];
    textured[1] = mural_header_textured_flags[1];
    textured[2] = mural_header_textured_flags[2];
    textured[3] = mural_header_textured_flags[3];
    textured[4] = mural_header_textured_flags[4];
    textured[5] = mural_header_textured_flags[5];
    textured[6] = mural_header_textured_flags[6];
    textured[7] = mural_header_textured_flags[7];
    textured[8] = mural_header_textured_flags[8];
    textured[9] = mural_header_textured_flags[9];
    textured[10] = mural_header_textured_flags[10];
    ids[0] = mural_header_sprite_ids[0];
    ids[1] = mural_header_sprite_ids[1];
    ids[2] = mural_header_sprite_ids[2];
    ids[3] = mural_header_sprite_ids[3];
    ids[4] = mural_header_sprite_ids[4];
    ids[5] = mural_header_sprite_ids[5];

    depth = -4090.0f;
    saved = text_style_get_depth();
    text_colour_stack_push();
    text_style_set_colour(0xFF201008);

    for (i = 0; i < 6; i++) {
        record = (MuralScreenDrawHeaderRecord *)sprite_file_find_group(mural_sprites, ids[i]);
        record->x_14 = (f32)((s32)record->x_14 + offset);
        if (textured[ids[i]] == 0) {
            if (mode > 1 || (mode <= 1 && ids[i] != 9 && ids[i] != 10)) {
                sprite_group_draw_quads_state_default(record, 0, 0, (void *)1, depth, 0.0f, 1.0f, 1.0f);
            }
        } else {
            shop_set_entry_texture_record(record, 0x5D);
            sprite_group_emit_to_ring_state2(record, 0, 0, 1.0f, 1.0f, depth, 0.0f, 1.0f, 1.0f,
                        TEXTURES((*(MuralScreenDrawHeaderOwner * *)&mural_sprite_model)));
        }
        record->x_14 = (f32)((s32)record->x_14 - offset);
        depth += 0.010000001f;
    }

    shop_panel_draw_indexed_variant((s16)(offset + 0x134), 0xC1, (s16)member);
    wanted_list_draw_poster_text((s16)(offset + 0x14E), 0x8A, (s16)(offset + 0x203), 0xA9, (s16)member);
    screen_rectangle_draw_textured((s16)(offset + 0x2A), 0xA1, (s16)(offset + 0x12A), 0x1A1, TEXTURES((*(MuralScreenDrawHeaderOwner * *)&mural_picture)), 0,
                1.0f, depth);
    text_style_set_depth(-27.5f);
    text_colour_stack_pop(1);
    text_style_set_depth(saved);
}

/* --- 0x801866B4: load the mural screen's archive --- */

/*
 * Departure from the decomp: the model
 * file model_load_register_textures parses from the archive's third entry keeps its retail layout with
 * guest addresses (model_data.h), so its records word (+0x04) and the first record's
 * texture list (+0x20) are read through HOST(), as src/game/battle/fn_8000AA58.c reads them;
 * the decomp's 8-byte pointers read the records word at host +0x08 and the list as 8
 * bytes. The first entry's address is kept as a pointer for sprite_file_index, where the decomp
 * passed it through an s32.
 * Port rule: preserve retail ABI and data assumptions;
 * decision 0008.
 *
 * Opens mural_screen_load_archive_path, copies its entry 2 and truncates the archive past it, parses the
 * copy's model and registers its textures (texture_cache_register_list), then allocates two 0x14-byte
 * sprite resources and indexes them from entries 0 and 1 (sprite_file_index).
 */

void mural_screen_load_archive(void) {
    DiscoveryArchive *archive;
    void *copy;
    void *entry;
    void *first_entry;
    s32 first;
    s32 end;

    archive = archive_load_whole(mural_screen_load_archive_path);
    (*(DiscoveryArchive * *)&mural_archive) = archive;

    first = archive_member_size(archive, 2);
    end = archive_total_size((*(DiscoveryArchive * *)&mural_archive));

    copy = arena_allocate_tracked(first);
    entry = archive_member_data((*(DiscoveryArchive * *)&mural_archive), 2);
    words_copy_block(copy, entry, first);

    (*(DiscoveryArchive * *)&mural_archive) = arena_allocate_or_move_list0((*(DiscoveryArchive * *)&mural_archive), end - first);

    (*(MuralScreenLoadArchiveResource * *)&mural_sprite_model) = model_load_register_textures(copy);
    texture_cache_register_list(HOST(((MuralScreenLoadArchiveResourceOwner *)HOST((*(MuralScreenLoadArchiveResource * *)&mural_sprite_model)->owner_04))->model_20));

    mural_sprites = arena_allocate_tracked(0x14);
    first_entry = archive_member_data((*(DiscoveryArchive * *)&mural_archive), 0);
    sprite_file_index(mural_sprites, first_entry);

    mural_sprites2 = arena_allocate_tracked(0x14);
    entry = archive_member_data((*(DiscoveryArchive * *)&mural_archive), 1);
    sprite_file_index(mural_sprites2, entry);
}
