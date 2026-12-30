/*
 * Automatic saves (--auto-save, decision 0063, docs/saves.md "Automatic saves"): every few
 * minutes the game is saved by itself, twice over.
 *
 * - A save state in one of three slots of their own (save_state_slots.cpp). It puts everything
 *   back as it was, but only in the version that made it.
 * - A save as the game's own menu writes it, in one of three files of their own, which Continue
 *   lists on a page called Automatic (save_files.c). It outlives an update.
 *
 * Each takes the place of the oldest of its three, and neither touches a slot or a file of the
 * player's. The states need save states on, the saves --save-files; with one of them off the other
 * is made alone.
 *
 * It saves where --save-anywhere would let the player save (skies_save_anywhere_refusal), at a
 * moment nobody is steering (auto_save_when.h). The image is the one the save menu builds
 * (save_build_image_from_game), so it loads as a save made anywhere does.
 *
 * Off by default, so recorded sessions and tests are as they were; the launcher turns it on. While
 * a --replay-pad file plays, and in the scene viewer, it does nothing. For tests,
 * SKIES_AUTO_SAVE=<seconds>,<seconds> sets the two waits, and lets it run in a replay.
 */

#include "auto_save.h"
#include "auto_save_when.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL_timer.h>
#include <dolphin/dvd.h>

#include "../../game/include/main_mode.h"
#include "../../host/platform.h"
#include "../savestate/save_state.h"
#include "../savestate/save_state_slots.h"

#define MODULE "skies::save"

#define TICKS 30
#define NEW_PLACE_SECONDS 180
#define SAME_PLACE_SECONDS 300

#define WORLD_MAP_ROUTE 99
#define PLACES 75 /* save_place_names */
#define CAMERA_STICK_DEAD 16

/* The save file (memory_card.c, src/formats/save_data.c): its comment, banner and icon, and the
 * image at +0x1440 with what the save menu adds to it as it is written. */
#define FILE_BYTES 0x6000
#define FILE_COMMENT 0x20
#define FILE_BANNER 0x40
#define FILE_BANNER_PALETTE 0xC40
#define FILE_ICON 0xE40
#define FILE_ICON_PALETTE 0x1240
#define FILE_IMAGE 0x1440
#define IMAGE_BYTES 0x3200
#define IMAGE_LOCATION 0x31E8
#define IMAGE_BYTE_50 0x31EA
#define IMAGE_PLAY_TIME 0x31EC
#define IMAGE_DATE 0x31F2
#define IMAGE_CHECKSUM 0x31FC

typedef struct PadRecord {
    uint32_t held_00; /* the stick's four directions among them */
    uint8_t pad_04[0x14];
    int16_t camera_stick_18[2];
} PadRecord;

/* date_stamp.c's, ten bytes. */
typedef struct DateStamp {
    uint16_t year;
    uint8_t month, day, hours, minutes, seconds, day_of_week, reserved;
} DateStamp;

extern PadRecord *pad_record_table[6];
extern int32_t main_mode;
extern uint8_t party_route[]; /* +0x04: the route, +0x08: its letter */
extern int8_t script_byte_variables[]; /* +0x2C: the last save point's place */
extern const char save_comment_text[];
extern const char memory_card_banner_path[];
extern const char memory_card_icon_path[];
extern void *save_build_image_from_game(void);
extern void arena_free_list0_clone(void *allocation);
extern int play_time_read(void);
extern int date_stamp_now(DateStamp *out);

static int enabled;
static int tested; /* SKIES_AUTO_SAVE is set */
static AutoSaveClock when = {NEW_PLACE_SECONDS * TICKS, SAME_PLACE_SECONDS * TICKS, 0, 0, 0, 0, 0};

void skies_auto_save_enable(int on) {
    const char *setting = getenv("SKIES_AUTO_SAVE");
    int new_place, same_place;

    enabled = on;
    if (setting != NULL && sscanf(setting, "%d,%d", &new_place, &same_place) == 2) {
        tested = 1;
        when.new_place = new_place * TICKS;
        when.same_place = same_place * TICKS;
    }
}

int skies_auto_save_enabled(void) { return enabled; }

void skies_auto_save_restart(void) { auto_save_restart(&when); }

static uint32_t big_endian(const uint8_t *word) {
    return (uint32_t)word[0] << 24 | (uint32_t)word[1] << 16 | (uint32_t)word[2] << 8 | word[3];
}

/* Copies the pixels and the palette of a texture file's first picture, as they are on the disc,
 * which is how the card has them. Leaves zeros when the disc has no such file. */
static void copy_picture(const char *path, uint8_t *pixels, uint32_t pixel_bytes, uint8_t *palette,
                         uint32_t palette_bytes) {
    const int entry = DVDConvertPathToEntrynum(path);
    size_t size = 0;
    uint8_t *file = entry >= 0 ? skies_disc_read_whole(entry, &size) : NULL;

    if (file != NULL && size >= 12) {
        /* The table's first entry is an image's record and a palette's; each has its data at +0x08. */
        const uint32_t table = big_endian(file + 8);
        for (int i = 0; i < 2; i++) {
            const uint32_t bytes = i == 0 ? pixel_bytes : palette_bytes;
            const uint32_t record = (uint64_t)table + 8 <= size ? big_endian(file + table + 4 * i) : 0;
            const uint32_t data = record != 0 && (uint64_t)record + 12 <= size ? big_endian(file + record + 8) : 0;
            if (data != 0 && (uint64_t)data + bytes <= size) {
                memcpy(i == 0 ? pixels : palette, file + data, bytes);
            }
        }
    }
    free(file);
}

static uint8_t pictures[FILE_IMAGE - FILE_BANNER]; /* the banner and the icon with their palettes */

/* Reads them from the disc, once. */
static void read_pictures(void) {
    static int read;

    if (read) {
        return;
    }
    read = 1;
    copy_picture(memory_card_banner_path, pictures, 0xC00, pictures + FILE_BANNER_PALETTE - FILE_BANNER, 0x200);
    copy_picture(memory_card_icon_path, pictures + FILE_ICON - FILE_BANNER, 0x400,
                 pictures + FILE_ICON_PALETTE - FILE_BANNER, 0x200);
}

/*
 * save_file (port; automatic saves).
 * Game: none; what the save menu does in card_menu_build_save_image, save_buffer_prepare_write and
 *   memory_card_write_save, without the menu.
 * In: the running game, with the player in the field or on the world map.
 * Out: whether the save was written.
 * Side effects: allocates the 0x3200-byte image from the game's arena and frees it again; writes
 *   one of the automatic files (skies_save_files_write_automatic). Reads the card's banner and icon
 *   from the disc the first time.
 * Confirmed: docs/saves.md, "Automatic saves".
 */
static int save_file(void) {
    static uint8_t file[FILE_BYTES];
    uint8_t *const kept = file + FILE_IMAGE;
    const int route = *(const int32_t *)(party_route + 4);
    char place[0x40];
    uint8_t *image;
    uint32_t checksum = 0;
    DateStamp now = {0};
    int32_t play_time = play_time_read();
    /* The name a save point left, as a save made anywhere has; the world map has its regions'. */
    int location = route == WORLD_MAP_ROUTE ? skies_state_region() : script_byte_variables[0x2C];
    uint16_t half;

    read_pictures();
    image = save_build_image_from_game();
    if (image == NULL) {
        return 0;
    }
    memset(file, 0, sizeof(file));
    memcpy(kept, image, IMAGE_BYTES);
    arena_free_list0_clone(image);

    half = (uint16_t)(location >= 0 && location < PLACES ? location : 0);
    memcpy(kept + IMAGE_LOCATION, &half, 2);
    half = (uint16_t)script_byte_variables[0x32];
    memcpy(kept + IMAGE_BYTE_50, &half, 2);
    memcpy(kept + IMAGE_PLAY_TIME, &play_time, 4);
    date_stamp_now(&now);
    memcpy(kept + IMAGE_DATE, &now, sizeof(now));
    for (size_t at = 0; at < IMAGE_CHECKSUM; at += 4) {
        uint32_t word;
        memcpy(&word, kept + at, 4);
        checksum ^= word;
    }
    memcpy(kept + IMAGE_CHECKSUM, &checksum, 4);

    memcpy(file + FILE_BANNER, pictures, sizeof(pictures));
    snprintf((char *)file, FILE_COMMENT, "%s", save_comment_text);
    skies_state_area(place, sizeof(place));
    snprintf((char *)file + FILE_COMMENT, 0x20, "Auto %.24s", place);
    if (!skies_save_file_to_retail(file, sizeof(file))) {
        return 0;
    }
    return skies_save_files_write_automatic(file);
}

/* Whether the player uses the controls: a button, a stick away from its middle, or the mouse on the camera. */
static int used(void) {
    const PadRecord *pad = pad_record_table[0];
    const int mouse = skies_mouse_camera_moved();

    return mouse || (pad != NULL && (pad->held_00 != 0 || abs(pad->camera_stick_18[0]) > CAMERA_STICK_DEAD ||
                                    abs(pad->camera_stick_18[1]) > CAMERA_STICK_DEAD));
}

/*
 * skies_auto_save_poll (port; automatic saves).
 * Game: none; the top of the main loop (skies_save_state_poll), once a tick.
 * In: whether the player has the controls, and the place.
 * Out: none.
 * Side effects: when one is due, writes the save and asks for the state, which is taken a tick or
 *   two later with its picture; "Autosaved" shows when they are made.
 * Confirmed: tests/host/auto_save_tests.c for when; docs/saves.md, "Automatic saves".
 */
void skies_auto_save_poll(void) {
    static int loads;
    const int place = *(const int32_t *)(party_route + 4) * 256 + party_route[8] + 1;
    int free_to_save, saved, state;
    uint64_t begun;
    double took;

    if (!enabled || (skies_pad_replaying() && !tested)) {
        return;
    }
    if (loads != skies_state_loads || (main_mode != MAIN_MODE_FIELD && main_mode != MAIN_MODE_BATTLE)) {
        loads = skies_state_loads;
        auto_save_restart(&when);
    }
    if (main_mode == MAIN_MODE_TITLE) { /* what the first one reads, while nobody plays yet */
        read_pictures();
        skies_state_slots_read();
    }
    free_to_save = skies_save_anywhere_refusal() == NULL && skies_state_blocked() == NULL;
    if (auto_save_soon(&when, free_to_save, place)) {
        skies_state_slots_automatic_soon();
    }
    if (!auto_save_tick(&when, free_to_save, used(), place)) {
        return;
    }
    begun = SDL_GetTicksNS();
    saved = skies_save_files && save_file();
    took = (double)(SDL_GetTicksNS() - begun) / 1e6;
    state = skies_state_slots_automatic();
    if (saved && !state) {
        skies_save_state_notice("Autosaved");
    }
    skies_log(SKIES_LOG_INFO, MODULE, "frame %u: automatic save on route %d%s%s (%.1f ms)", skies_vi_frames(),
              *(const int32_t *)(party_route + 4), saved ? ", a save" : "", state ? ", a state asked for" : "", took);
}
