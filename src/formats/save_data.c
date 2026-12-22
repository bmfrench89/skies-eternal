/*
 * The game's save file in retail byte order (decision 0016, docs/saves.md).
 *
 * A save is one 0x6000-byte card file (memory_card_write_save): the comment at +0x00, the banner
 * and its palette at +0x40/+0xC40, the icon and its palette at +0xE40/+0x1240 (copied
 * from the disc's TPL files in disc order, save_menu_relocate_tpl), and at +0x1440 the 0x3200-byte
 * image save_build_image_from_game, card_menu_build_save_image and card_menu_probe_then_slot_choice build and save_restore_game_from_image restores. The
 * image is the game's state copied as it lies in memory, so on the console its scalars
 * are big-endian; the port keeps them in host order, at the widths the units store them.
 * Each scalar the units read wider than a byte is listed here and reversed; bytes stay.
 * The image's checksum (+0x31FC, save_buffer_prepare_write and save_checksum_words) is a XOR of its 0xC7F
 * words: it is recomputed in the order the image is written in.
 *
 * The image (retail offsets), with the units that give each width:
 *   +0x0000 "EA_LEGEND v1.01" (save_image_signature), bytes
 *   +0x0010 game_progress, 0x16A0 bytes (save_build_image_from_game):
 *           six 0x5C-byte character records (battle_phase_victory_results, party_member_derive_numbers, party_member_reset_from_growth,
 *           party_member_record, party_member_set_accessory..party_member_set_weapon, ship_battle_apply_result): +0x10..+0x22 halfwords,
 *           +0x24/+0x28 words, +0x3A..+0x42 halfwords, +0x44..+0x58 six words (the
 *           element experience, battle_phase_victory_results); the name and the rest bytes;
 *           +0x342..+0x348 halfwords and +0x34C (gold)/+0x350 words (battle_phase_victory_results,
 *           save_data_sum_category, script_statistics_text_build, ship_battle_apply_result);
 *           +0x354..+0xB4C 0x1FE item and ship-part cells {s16 id; s8 count; u8}
 *           (inventory_query_equipment, inventory_query_items, ship_summary_restore_lists);
 *           +0xC62..+0xC68 halfwords and +0xC6C/+0xC70 words (party_store_reset, save_data_sum_category);
 *           +0x157C a word and +0x1580..+0x158E halfwords of the ship record
 *           (ship_summary_write_back_party, ship_stats_preset_install, ship_equipment_remove_from_inventory);
 *   +0x16B0 the route (word), +0x16B4 its letter (party_route)
 *   +0x16E8 the field pose and +0x1704 the world map pose: three floats and three
 *           words each (field_persistent_state +0x38/+0x54); +0x1700/+0x171C the halfwords
 *           save_restore_game_from_image reads (saved_pose_floors), which nothing writes
 *   +0x2370 event_flag_bits, 0xD58 bytes of event flag words (every unit reads it as words)
 *   +0x30C8 script_byte_variables, 0x120 bytes (every unit reads it as bytes)
 *   +0x31E8 the location (halfword), +0x31EA script_byte_variables[0x32] (halfword), +0x31EC the
 *           play time in seconds (word) (card_menu_build_save_image, card_menu_probe_then_slot_choice)
 *   +0x31F2 the first ten bytes of save_header_selection: a halfword and eight bytes (save_buffer_prepare_write)
 *   +0x31FC the checksum
 */

#include "platform.h"

/* --retail-card-pacing (src/app/main.c): see src/game/menus/fn_801A2D60.c. */
int skies_retail_card_pacing;

#include <stdint.h>
#include <string.h>

#define FILE_SIZE 0x6000u
#define IMAGE_OFFSET 0x1440u
#define IMAGE_SIZE 0x3200u
#define CHECKSUM_OFFSET 0x31FCu
#define STATE 0x10u /* game_progress in the image */

static const char header[] = "EA_LEGEND";

/* `count` scalars of `width` bytes, `stride` bytes apart, from `offset` in the image. */
typedef struct SaveRun {
    uint16_t offset;
    uint16_t count;
    uint8_t width;
    uint8_t stride;
} SaveRun;

#define CHARACTER(i)                                                                     \
    {STATE + 0x5C * (i) + 0x10, 10, 2, 2}, {STATE + 0x5C * (i) + 0x24, 2, 4, 4},         \
        {STATE + 0x5C * (i) + 0x3A, 5, 2, 2}, {STATE + 0x5C * (i) + 0x44, 6, 4, 4}

static const SaveRun runs[] = {
    CHARACTER(0), CHARACTER(1), CHARACTER(2), CHARACTER(3), CHARACTER(4), CHARACTER(5),
    {STATE + 0x342, 4, 2, 2},
    {STATE + 0x34C, 2, 4, 4},
    {STATE + 0x354, (0xB4C - 0x354) / 4, 2, 4},
    {STATE + 0xC62, 4, 2, 2},
    {STATE + 0xC6C, 2, 4, 4},
    {STATE + 0x157C, 1, 4, 4},
    {STATE + 0x1580, 8, 2, 2},
    {0x16B0, 1, 4, 4},
    {0x16E8, 6, 4, 4},
    {0x1700, 1, 2, 2},
    {0x1704, 6, 4, 4},
    {0x171C, 1, 2, 2},
    {0x2370, 0xD58 / 4, 4, 4},
    {0x31E8, 2, 2, 2},
    {0x31EC, 1, 4, 4},
    {0x31F2, 1, 2, 2},
};

static void reverse(uint8_t *bytes, unsigned int width) {
    for (unsigned int i = 0; i < width / 2; i++) {
        uint8_t byte = bytes[i];
        bytes[i] = bytes[width - 1 - i];
        bytes[width - 1 - i] = byte;
    }
}

/* Reverses every listed scalar: host order to retail's and back. */
static void swap_image(uint8_t *image) {
    for (size_t r = 0; r < sizeof(runs) / sizeof(runs[0]); r++) {
        for (unsigned int i = 0; i < runs[r].count; i++) {
            reverse(image + runs[r].offset + i * runs[r].stride, runs[r].width);
        }
    }
}

static uint32_t load_be(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static void store_be(uint8_t *p, uint32_t value) {
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

static uint32_t checksum_be(const uint8_t *image) {
    uint32_t sum = 0;
    for (unsigned int i = 0; i < CHECKSUM_OFFSET; i += 4) {
        sum ^= load_be(image + i);
    }
    return sum;
}

static uint32_t checksum_host(const uint8_t *image) {
    uint32_t sum = 0;
    for (unsigned int i = 0; i < CHECKSUM_OFFSET; i += 4) {
        uint32_t word;
        memcpy(&word, image + i, 4);
        sum ^= word;
    }
    return sum;
}

static int is_save_file(const uint8_t *file, unsigned int length) {
    return length == FILE_SIZE && memcmp(file + IMAGE_OFFSET, header, sizeof(header) - 1) == 0;
}

int skies_save_file_to_retail(unsigned char *file, unsigned int length) {
    uint8_t *image = file + IMAGE_OFFSET;

    if (!is_save_file(file, length)) {
        return 0;
    }
    swap_image(image);
    store_be(image + CHECKSUM_OFFSET, checksum_be(image));
    return 1;
}

int skies_save_file_from_retail(unsigned char *file, unsigned int length) {
    uint8_t *image = file + IMAGE_OFFSET;
    uint32_t sum;

    if (!is_save_file(file, length)) {
        return 0;
    }
    if (checksum_be(image) != load_be(image + CHECKSUM_OFFSET)) {
        /* A damaged save stays as read: the game's own check (card_menu_wait_read_and_restore, memory_card_scan_slot)
         * then reports it. */
        skies_log(SKIES_LOG_WARNING, "skies::save", "a save's checksum does not hold; it is left as read");
        return 0;
    }
    swap_image(image);
    sum = checksum_host(image);
    memcpy(image + CHECKSUM_OFFSET, &sum, 4);
    return 1;
}
