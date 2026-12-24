/*
 * The sprite groups, frame tables and sprite-ring records of the asm-owned sprite
 * units: the frame-table builders sprite_frame_table_build_small and sprite_frame_table_build, the group emitters
 * sprite_group_emit_to_ring, sprite_group_emit_to_ring_state, sprite_group_emit_to_ring_state2 and sprite_group_emit_to_ring_logo, and the sprite draw
 * sprite_draw_record. porting rules: "Assembly-owned replacement boundaries" (see
 * the development notes); Decision 0008.
 *
 * - A sprite group (0x1C bytes) and its tables are game data in retail layout: the
 *   title's groups are .data objects in the retail image (title_start_group and its
 *   neighbours), so the words at +0x00 (texture records) and +0x04 (entries) hold
 *   guest addresses (guest.h) and are read through HOST().
 * - A frame table is built by sprite_frame_table_build_small/sprite_frame_table_build: 0x14-byte records of s16
 *   only, so it has one layout on both.
 * - A sprite record is what sprite_draw_record draws. Retail's is 0x20 bytes with the
 *   texture list at +0x18 and the frame table at +0x1C; the C units that build one
 *   (plain_sprite_draw, sprite_group_draw_through_ring, menu_draw_sprite_with_texture_table, esahaiti_proximity_step, map_marker_draw_oriented, field_puzzle_controller_task,
 *   the window_effect_fading_copy_task .. window_effect_popping_icon_task effects) compile to the host layout, with the two
 *   pointers at +0x18 and +0x20 (0x28 bytes), and the emitters write that layout into
 *   the 0x20-byte slots of the sprite ring sprite_ring, as sprite_group_draw_through_ring does through
 *   sprite_ring_next_record. A record is drawn as soon as it is written, so its last 8 bytes
 *   only overwrite the start of the next slot, which is rewritten before its own use;
 *   slot 1999's reach 8 bytes past the 0xFA00-byte ring that sprite_ring_allocate allocates.
 * - A sprite resource (0x14 bytes) indexes a sprite file (sprite_files.h): sprite_file_index,
 *   sprite_file_index_from_aram and sprite_file_load_by_path fill it, sprite_file_find_group looks a group up in it, and
 *   sprite_file_release_table / sprite_file_release release it. It keeps retail's layout with guest addresses:
 *   nine callers allocate it at 0x14 bytes (battle_sprites_load, mural_screen_load_archive, field_menu_load_archive,
 *   discovery_archive_load, route_archive_load, ship_gauge_group_load_resources, worldmap_screen_task, wanted_list_load_archive, menu_resource_root_load), and
 *   battle_results_run_frame embeds one in its block at +0x15F8 with a flag at +0x160C. Those six
 *   units are the only ones that read its fields.
 * - The indexers relocate each group in place: +0x00 becomes the guest address of the
 *   file's data (where the texture records start) and +0x04 the guest address of the
 *   group's entry list, so a group reads as above once indexed.
 */

#ifndef SKIES_OVERRIDE_SPRITE_H
#define SKIES_OVERRIDE_SPRITE_H

#include "guest.h"

typedef signed short s16;
typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;
typedef float f32;

/* A texture record of a group: the texture key and its UV rectangle. */
typedef struct SpriteTexture {
    s32 key_00;
    f32 u0_04;
    f32 v0_08;
    f32 u1_0C;
    f32 v1_10;
} SpriteTexture;

/* An entry of a group: its texture record, its rectangle and its ARGB colour. */
typedef struct SpriteEntry {
    s32 texture_00;
    f32 x0_04;
    f32 y0_08;
    f32 x1_0C;
    f32 y1_10;
    u32 color_14;
    u8 pad_18[0x1C];
} SpriteEntry;

typedef struct SpriteGroup {
    GuestPtr textures_00; /* SpriteTexture[] */
    GuestPtr entries_04;  /* SpriteEntry[count] */
    u32 count_08;
    u8 pad_0C[8];
    f32 origin_x_14;
    f32 origin_y_18;
} SpriteGroup;

/* A frame-table record: sizes, the half sizes used as the pivot, 256 x the texture
 * coordinates, the texture key; +0x12 is never written. */
typedef struct SpriteFrame {
    s16 w_00;
    s16 h_02;
    s16 half_w_04;
    s16 half_h_06;
    s16 u0_08;
    s16 v0_0A;
    s16 u1_0C;
    s16 v1_0E;
    s16 key_10;
    s16 pad_12;
} SpriteFrame;

_Static_assert(sizeof(SpriteTexture) == 0x14, "a group's texture record is 0x14 bytes");
_Static_assert(sizeof(SpriteEntry) == 0x34, "a group entry is 0x34 bytes");
_Static_assert(sizeof(SpriteGroup) == 0x1C, "a sprite group is 0x1C bytes");
_Static_assert(sizeof(SpriteFrame) == 0x14, "a frame-table record is 0x14 bytes");

/* Host layout (see above): the pointers sit at +0x18 and +0x20. */
typedef struct SpriteRecord {
    f32 x_00;
    f32 y_04;
    f32 z_08;
    f32 scale_x_0C;
    f32 scale_y_10;
    s32 angle_14; /* s16 angle units */
    void *texture_18;
    SpriteFrame *frames_1C;
} SpriteRecord;

/* A sprite file's index (sprite_file_index and its siblings). */
typedef struct SpriteResource {
    GuestPtr data_00;    /* u8[]: the file's data, after the offset table */
    s32 count_04;        /* groups */
    GuestPtr offsets_08; /* u32[count]: each group's offset from data_00 (the file's +0x04) */
    GuestPtr table_0C;   /* u32[count]: allocated and zeroed by the indexer */
    GuestPtr file_10;    /* the file */
} SpriteResource;

_Static_assert(sizeof(SpriteResource) == 0x14, "a sprite resource is 0x14 retail bytes");

/* The sprite ring: 2000 slots of 0x20 bytes (sprite_ring_allocate, sprite_ring_next_record). */
#define SPRITE_RING_SLOTS 2000
#define SPRITE_RING_STRIDE 0x20

/*
 * A sprite model: a model file (model_data.h) loaded for its texture list, which is
 * at +0x20 of the record its +0x04 word names. Both words are guest addresses.
 */
typedef struct SpriteModelRecord {
    u8 pad_00[0x20];
    GuestPtr textures_20;
} SpriteModelRecord;

typedef struct SpriteModel {
    u8 pad_00[4];
    GuestPtr records_04;
} SpriteModel;

extern u8 *sprite_ring;         /* the sprite ring: 2000 records 0x20 bytes apart */
extern SpriteModel *battle_menu_sprite_model; /* the battle menu's sprite model */
extern SpriteModel *party_window_sprite_model; /* the party window's */
extern SpriteModel *menu_sprite_model; /* the menu's */
extern SpriteModel *field_menu_status_model;
extern s32 sprite_ring_index;         /* the ring's index */

#endif
