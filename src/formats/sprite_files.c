/*
 * Sprite files in host byte order (src/game/include/sprite_files.h; plan section 5.3, "Byte
 * order of disc data"; decision 0008 for the address words).
 *
 * A sprite file holds the sprite groups (src/game/include/sprite.h) of a screen. The ARAM cache
 * (aram_cache_fill_step, from aram_cache_file_paths) keeps two: entry 1 /battle/hrsbincw.bin (the battle
 * menus, battle_menu_sprites) and entry 2 /battle/hrsbinpcwin.bin (the party window,
 * party_window_sprites), which battle_sprites_load indexes through sprite_file_index_from_aram. The field indexes
 * /field/HRS_BEND.BIN through sprite_file_load_by_path and the .bin members of its .mll archives
 * (wanted, save_hrs, shop_hrs, shop_hrse, HrsBin_sbp, HrsBin_Status, HrsBin_Hakken,
 * hrs_wmap, ln_test) through sprite_file_index. Each indexer converts the file here, in place,
 * right before it relocates it: aram_cache_read_back returns a fresh copy of an ARAM entry on every
 * call, file_load_whole a fresh read, and the archives are read again for every screen.
 * Offsets below count from the start of the file unless they say otherwise.
 *
 * Header:
 *   +0x00 s32 count          groups; the indexers (resource count_04, their loops)
 *   +0x04 u32 offsets[count] each group's offset from the data; the indexers and
 *                            sprite_file_find_group (data + offsets[i])
 * Data, from 4 + 4 * count (the indexers' data_00):
 *   texture records, 0x14 bytes each, from the data's start (a group's +0x00 word names
 *   that start), indexed by an entry's +0x00 (sprite_frame_table_build_small, sprite_frame_table_build):
 *     +0x00 s32 key          sprite_frame_table_build_small / sprite_frame_table_build (the frame's s16 key)
 *     +0x04 f32 u0, +0x08 f32 v0, +0x0C f32 u1, +0x10 f32 v1
 *                            sprite_frame_table_build_small / sprite_frame_table_build (x 256, to s16)
 *   an 8-byte trailer after the last texture record: {u32 the data's offset, u32 the
 *   texture count}, little-endian on the disc; read by no unit.
 *   entry lists, 0x34 bytes per entry, each list named by a group's +0x04 word:
 *     +0x00 s32 texture      the texture record's index; sprite_frame_table_build_small, sprite_frame_table_build
 *     +0x04 f32 x0, +0x08 f32 y0
 *                            sprite_frame_table_build_small / sprite_frame_table_build (size), the group emitters
 *                            sprite_group_emit_to_ring, sprite_group_emit_to_ring_state, sprite_group_emit_to_ring_state2, sprite_group_emit_to_ring_logo
 *                            (position); battle_status_draw_member_row, battle_gauge_hud_task (+0x04)
 *     +0x0C f32 x1, +0x10 f32 y1
 *                            sprite_frame_table_build_small / sprite_frame_table_build (size); battle_status_draw_member_row and
 *                            battle_gauge_hud_task write +0x0C
 *     +0x14 u32 colour       ARGB; the group emitters (>> 24 the alpha), battle_status_draw_member_row
 *                            (packed_colour_scale_bytes takes the word, the new colour is stored
 *                            whole), battle_menu_draw_window, battle_wheel_menu_task, battle_gauge_hud_task;
 *                            battle_menu_draw_rows reads it as an s32
 *     +0x18 .. +0x33         read by no unit; on the disc 0, then three
 *                            {u32 colour, u32 0} pairs (the other corners)
 *   groups, 0x1C bytes each, at data + offsets[i] (sprite_file_find_group's result, copied whole by
 *   sprite_copy_draw_context_head as seven words):
 *     +0x00 u32              on the disc the data's offset; the indexers store the
 *                            data's guest address (textures_00)
 *     +0x04 u32              the entry list's offset from the file; the indexers make it
 *                            the list's guest address (entries_04)
 *     +0x08 u32 count        entries; the group emitters, sprite_frame_table_build_small, sprite_frame_table_build
 *     +0x0C f32, +0x10 f32   copied by sprite_copy_draw_context_head (declared f32), read by no unit
 *     +0x14 f32 x, +0x18 f32 y
 *                            the origin; the group emitters, battle_menu_icon_task, battle_status_draw_member_row,
 *                            battle_hud_draw_number4, battle_wheel_menu_task, battle_menu_draw_window, battle_menu_draw_rows,
 *                            title_text_step, title_text_radial_layout, battle_gauge_hud_task
 *
 * Every field is a 32-bit word and no unit reads part of one, so the conversion swaps
 * every word from the file's start to the end of its last structure (header, texture
 * records up to the highest index an entry names, entry lists, groups); the trailer is
 * swapped with them and stays unread. On every sprite file on the disc (32) these cover
 * the whole file, with nothing but the trailer between them and no structure shared or
 * overlapping.
 *
 * The big-endian form is recognised by its count: the disc's are 1..0x91, and a count of
 * 1..0xFFFF reads as at least 0x10000 in the other byte order.
 */

#include "platform.h"
#include "../game/include/sprite_files.h"

#include <stdint.h>

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "sprite_files.c converts big-endian disc data for a little-endian host"
#endif

#define MODULE "skies::sprite"

#define COUNT_LIMIT 0xFFFFu   /* groups, entries per group */
#define TEXTURE_SIZE 0x14u
#define ENTRY_SIZE 0x34u
#define GROUP_SIZE 0x1Cu

static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

static uint32_t native32(const uint8_t *p) { return (uint32_t)p[3] << 24 | (uint32_t)p[2] << 16 | (uint32_t)p[1] << 8 | p[0]; }

static void swap32(uint8_t *p)
{
    uint8_t t0 = p[0], t1 = p[1];

    p[0] = p[3];
    p[1] = p[2];
    p[2] = t1;
    p[3] = t0;
}

/* Whether [offset, offset + size) lies within `length` (0: unknown, so it does). */
static int fits(uint64_t offset, uint64_t size, unsigned int length)
{
    return length == 0 || offset + size <= length;
}

int skies_sprite_file_to_host(void *file, unsigned int length)
{
    uint8_t *bytes = file;
    uint32_t count;
    uint32_t data;
    uint64_t end;
    int64_t textures;
    uint32_t i;
    uint32_t k;

    if (bytes == 0 || !fits(0, 4, length)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "sprite file %p: no header in 0x%X bytes", file, length);
        return 0;
    }
    count = be32(bytes);
    if (count == 0 || count > COUNT_LIMIT) {
        count = native32(bytes);
        if (count != 0 && count <= COUNT_LIMIT) {
            skies_log(SKIES_LOG_WARNING, MODULE, "sprite file %p is already in host order; left as it is", file);
        } else if (count != 0) {
            skies_log(SKIES_LOG_ERROR, MODULE, "sprite file %p: count 0x%08X; not a sprite file", file, be32(bytes));
        }
        return 0;
    }
    data = 4 + 4 * count;
    if (!fits(0, data, length)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "sprite file %p: %u groups do not fit in 0x%X bytes; left as it is", file,
                  count, length);
        return 0;
    }

    end = data;
    textures = 0;
    for (i = 0; i < count; i++) {
        uint64_t group = (uint64_t)data + be32(bytes + 4 + 4 * i);
        uint32_t entries;
        uint32_t entry_count;

        if ((group & 3) != 0 || !fits(group, GROUP_SIZE, length)) {
            skies_log(SKIES_LOG_ERROR, MODULE, "sprite file %p: group %u at +0x%llX is outside its 0x%X bytes; "
                      "left as it is", file, i, (unsigned long long)group, length);
            return 0;
        }
        entries = be32(bytes + group + 4);
        entry_count = be32(bytes + group + 8);
        if ((entries & 3) != 0 || entry_count > COUNT_LIMIT ||
            !fits(entries, (uint64_t)entry_count * ENTRY_SIZE, length)) {
            skies_log(SKIES_LOG_ERROR, MODULE, "sprite file %p: group %u names %u entries at +0x%X, outside its "
                      "0x%X bytes; left as it is", file, i, entry_count, entries, length);
            return 0;
        }
        for (k = 0; k < entry_count; k++) {
            int32_t texture = (int32_t)be32(bytes + entries + k * ENTRY_SIZE);

            if (texture + (int64_t)1 > textures) {
                textures = texture + (int64_t)1;
            }
        }
        if (group + GROUP_SIZE > end) {
            end = group + GROUP_SIZE;
        }
        if ((uint64_t)entries + (uint64_t)entry_count * ENTRY_SIZE > end) {
            end = (uint64_t)entries + (uint64_t)entry_count * ENTRY_SIZE;
        }
    }
    if (!fits(data, (uint64_t)textures * TEXTURE_SIZE, length)) {
        skies_log(SKIES_LOG_ERROR, MODULE, "sprite file %p: %lld texture records do not fit in 0x%X bytes; left as "
                  "it is", file, (long long)textures, length);
        return 0;
    }
    if (data + (uint64_t)textures * TEXTURE_SIZE > end) {
        end = data + (uint64_t)textures * TEXTURE_SIZE;
    }

    for (k = 0; k + 4 <= end; k += 4) {
        swap32(bytes + k);
    }
    skies_log(SKIES_LOG_DEBUG, MODULE, "sprite file %p: %u groups, %lld texture records, 0x%llX bytes converted", file,
              count, (long long)textures, (unsigned long long)end);
    return 1;
}
