/*
 * Save files (--save-files, decision 0032, docs/saves.md): the game's save and Continue
 * screens list your saves without the memory card around them. The menu skips its
 * "which memory card" question and goes to slot A's list, and L and R turn its pages:
 * seven files a page, as retail lists them, fourteen pages, 98 saves.
 *
 * The saves stay where card mode keeps them: one retail-format file each in slot A's GCI
 * folder (<user folder>/USA/Card A, decision 0016), named as the game names them,
 * SA_LEGENDS.000 to SA_LEGENDS.097. Page 1 is SA_LEGENDS.000 to .006, the seven files
 * card mode and Dolphin list, so the two modes share a folder. The card menu's own code
 * does the work; this file keeps the page, maps a row of the page to its file number,
 * picks the page a menu opens on (the newest save's, as retail's load list puts its
 * cursor on the newest save) and reads the page buttons. src/game/menus/memory_card.c
 * and save_menu.c call it where they name a file or read the list's buttons.
 *
 * --import-card <file> copies the Skies saves out of a Dolphin memory card image (.raw,
 * .gcp) or a single .gci into the folder as the card starts, each into the lowest free
 * number. It never overwrites a file, and skips a save the folder already holds. It
 * works in card mode too, where only files 1 to 7 show. The European game's saves come in
 * as well, as the US game's: only the card's directory entry tells them apart
 * (docs/saves.md, "European saves").
 */

#include "platform.h"

#include <aurora/card.h>
#include <dolphin/card.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::save"

#define GAME "GEAE"
#define MAKER "8P"
#define EUROPEAN_GAME "GEAP"
#define SAVE_PREFIX "SA_LEGENDS."

#define SLOTS_PER_PAGE 7
#define PAGES 14
/* 98 files: the card's directory has 127 entries (aurora lib/card/Constants.hpp
 * MaxFiles), so a folder of saves leaves room for other games' files. */
#define FILES (SLOTS_PER_PAGE * PAGES)

/* A save's card file: the 0x40-byte GCI header (the card's directory entry) and
 * 0x6000 bytes of file (decision 0016). The header names the file at +0x08. */
#define GCI_HEADER 0x40
#define GCI_NAME 0x08
#define SAVE_BYTES 0x6000
#define GCI_BYTES (GCI_HEADER + SAVE_BYTES)

/* The image's last-save date (src/formats/save_data.c): +0x31F2 in the image at file
 * +0x1440, a big-endian halfword year, then month, day, hours, minutes, seconds. Read
 * from the card in one 0x200-byte segment. */
#define DATE_SEGMENT 0x4600
#define DATE_IN_SEGMENT (0x1440 + 0x31F2 - DATE_SEGMENT)

#define BUTTON_RIGHT 0x0002u
#define BUTTON_LEFT 0x0001u
#define BUTTON_R 0x0020u
#define BUTTON_L 0x0040u

/* The game's pad records (save_anywhere.c): pressed this frame at +0x08. */
typedef struct PadRecord {
    uint32_t held_00;
    uint32_t pad_04;
    uint32_t pressed_08;
} PadRecord;
extern PadRecord *pad_record_table[6];

int skies_save_files;
#include "../savestate/kept_begin.h" /* save states keep the save menu's page */
static int page;
static int page_chosen;
static int list_shown;
#include "../savestate/kept_end.h"
static const char *import_path;

void skies_save_files_enable(int on) {
    skies_save_files = on;
}

int skies_save_files_page(void) {
    return page;
}

int skies_save_files_pages(void) {
    return PAGES;
}

unsigned int skies_save_files_number(unsigned int slot) {
    return skies_save_files ? (unsigned int)page * SLOTS_PER_PAGE + slot : slot;
}

void skies_save_files_menu_opened(void) {
    page_chosen = 0;
    list_shown = 0;
}

int skies_save_files_list_shown(void) {
    return list_shown;
}

void skies_save_files_set_list_shown(void) {
    list_shown = 1;
}

/*
 * skies_card_menu_trace_state: log the card menu's state changes (port only).
 *
 * Game: none; a debugging aid for the save and load screens' flow, in card mode and with
 *   --save-files. card_menu_task calls it before each state's handler.
 * In: state, the menu task's state (+0x19), an index into card_menu_states; the environment
 *   variable SKIES_CARD_MENU_TRACE, read once.
 * Out: none.
 * Side effects: with SKIES_CARD_MENU_TRACE set, logs "card menu: frame N state 0xSS
 *   <handler>" when the state differs from the last one logged.
 * Confirmed: the handler names are the table's 33 words, read from the DOL's disassembly
 *   (docs/saves.md); traced in runs, 2026-11-20.
 */
void skies_card_menu_trace_state(int state) {
    static const char *const handlers[0x21] = {
        "save_menu_state0", "card_menu_state_load_resources", "card_menu_build_channel_screen",
        "card_menu_state_probe_cards", "card_menu_choose_channel", "save_menu_card_probe",
        "card_menu_probe_then_scan", "card_menu_act_on_scan", "card_menu_probe_until_settled",
        "card_menu_probe_then_slot_choice", "card_menu_probe_when_settled", "card_menu_wait_message_until_a",
        "card_menu_move_displays_by_channel", "card_menu_close_question", "card_menu_open_question",
        "card_menu_confirm_save_or_load", "card_menu_state_close_lists_then_choose",
        "card_menu_start_load_or_write", "card_menu_wait_read_and_restore", "card_menu_return_from_slot_list",
        "card_menu_wait_save_written", "card_menu_timed_message", "card_menu_state_settle_then_choose",
        "card_menu_slot_list", "card_menu_open_question_handler", "card_menu_format_question",
        "card_menu_state_formatting", "card_menu_wait_a_or_b", "card_menu_start_display_moves",
        "card_menu_state_wait_displays", "card_menu_state_fade_out", "card_menu_drop_backdrop_and_close",
        "card_menu_state_close",
    };
    static int traced = -1;
    static int last = -1;

    if (traced < 0) {
        traced = getenv("SKIES_CARD_MENU_TRACE") != NULL;
    }
    if (!traced || state == last) {
        return;
    }
    last = state;
    skies_log(SKIES_LOG_INFO, MODULE, "card menu: frame %u state 0x%02X %s", skies_vi_frames(), state,
              state >= 0 && state < 0x21 ? handlers[state] : "?");
}

/* The list's page as slot A's button shows it (save_display_draw_choice_box). */
const char *skies_save_files_page_label(void) {
    static char label[24];

    snprintf(label, sizeof(label), "Page %d/%d", page + 1, PAGES);
    return label;
}

/* The number n of SA_LEGENDS.nnn, or -1 for another name. */
static int save_number(const char *name) {
    size_t prefix = strlen(SAVE_PREFIX);
    char *end;
    long number;

    if (strncmp(name, SAVE_PREFIX, prefix) != 0 || strlen(name) != prefix + 3) {
        return -1;
    }
    number = strtol(name + prefix, &end, 10);
    return *end == '\0' && number >= 0 ? (int)number : -1;
}

/* Reads the save's last-save date as one comparable number; 0 when it cannot. */
static uint64_t save_date(s32 channel, s32 file) {
    static uint8_t segment[0x200] __attribute__((aligned(32)));
    CARDFileInfo info;
    uint64_t date = 0;

    if (CARDFastOpen(channel, file, &info) != CARD_RESULT_READY) {
        return 0;
    }
    if (CARDRead(&info, segment, sizeof(segment), DATE_SEGMENT) == CARD_RESULT_READY) {
        const uint8_t *stamp = segment + DATE_IN_SEGMENT;

        date = (uint64_t)(stamp[0] << 8 | stamp[1]);
        for (int i = 2; i < 7; i++) {
            date = date << 8 | stamp[i];
        }
    }
    CARDClose(&info);
    return date;
}

/* Called by the slot scan once it has mounted the card (memory_card_scan_slot): the
 * first scan of a menu opens it on the page of the newest save, by the date the game
 * stamps in it, the later save winning a tie as on retail's load list
 * (card_menu_file_list_entry); with no save, page 1. Page flips scan again and keep
 * their page. */
void skies_save_files_choose_page(s32 channel) {
    uint64_t newest = 0;
    int newest_number = -1;

    if (!skies_save_files || page_chosen) {
        return;
    }
    page_chosen = 1;
    for (s32 file = 0; file < 127; file++) {
        CARDStat stat;
        int number;
        uint64_t date;

        if (CARDGetStatus(channel, file, &stat) != CARD_RESULT_READY ||
            memcmp(stat.gameName, GAME, 4) != 0 || memcmp(stat.company, MAKER, 2) != 0) {
            continue;
        }
        number = save_number(stat.fileName);
        if (number < 0 || number >= FILES) {
            continue;
        }
        date = save_date(channel, file);
        if (newest_number < 0 || date > newest || (date == newest && number > newest_number)) {
            newest = date;
            newest_number = number;
        }
    }
    page = newest_number < 0 ? 0 : newest_number / SLOTS_PER_PAGE;
    skies_log(SKIES_LOG_INFO, MODULE, "save files: page %d of %d%s", page + 1, PAGES,
              newest_number < 0 ? " (no saves yet)" : ", with the newest save");
}

/* Called by the save list each frame it takes input (card_menu_probe_then_slot_choice):
 * L or left turns back a page, R or right on, wrapping at the ends. Returns 1 when the
 * page changed, so the list scans the new page. */
int skies_save_files_flip(void) {
    uint32_t pressed;

    if (!skies_save_files || pad_record_table[0] == NULL) {
        return 0;
    }
    pressed = pad_record_table[0]->pressed_08;
    if ((pressed & (BUTTON_L | BUTTON_LEFT)) != 0) {
        page = (page + PAGES - 1) % PAGES;
    } else if ((pressed & (BUTTON_R | BUTTON_RIGHT)) != 0) {
        page = (page + 1) % PAGES;
    } else {
        return 0;
    }
    skies_log(SKIES_LOG_INFO, MODULE, "save files: page %d of %d", page + 1, PAGES);
    return 1;
}

/* --import-card */

void skies_save_files_import_from(const char *path) {
    import_path = path;
}

static int read_whole(const char *path, uint8_t *buffer, size_t capacity, size_t *size) {
    FILE *file = fopen(path, "rb");

    if (file == NULL) {
        return 0;
    }
    *size = fread(buffer, 1, capacity, file);
    int more = fgetc(file) != EOF;
    fclose(file);
    return !more;
}

/* The path of the folder's file for save number n. */
static int folder_file(const char *folder, int number, char *path, size_t capacity) {
    char name[CARD_FILENAME_MAX + 1];
    char file[96];

    snprintf(name, sizeof(name), SAVE_PREFIX "%03d", number);
    if (aurora_card_gci_filename(GAME, MAKER, name, file, sizeof(file)) == 0) {
        return 0;
    }
    return snprintf(path, capacity, "%s/%s", folder, file) < (int)capacity;
}

/*
 * import_one: puts one save's GCI bytes into the folder.
 *
 * Game: none; --import-card's work on each save. The card finds a save by game code
 *   (memory_card_find_skies_save), so a European one takes the US code and is then an
 *   ordinary save. Its 0x6000 bytes stay as they were.
 * In: folder, slot A's GCI folder; gci and size, the save's file; from, its name for the log.
 * Out: 1 when it was copied; 0 when it is not a Skies save, is there already, or cannot be written.
 * Side effects: writes the folder's lowest free file; changes gci's game code and file name.
 * Confirmed: the European executable's save code against the US one's (docs/saves.md,
 *   "European saves"); tests/host/save_import_tests.c.
 */
static int import_one(const char *folder, uint8_t *gci, size_t size, const char *from) {
    static uint8_t existing[GCI_BYTES + 1];
    char path[1200];
    int free_number = -1;
    int european = size == GCI_BYTES && memcmp(gci, EUROPEAN_GAME, 4) == 0;

    if (size != GCI_BYTES || (!european && memcmp(gci, GAME, 4) != 0) || memcmp(gci + 4, MAKER, 2) != 0) {
        skies_log(SKIES_LOG_WARNING, MODULE, "--import-card: %s is not a Skies save, skipped", from);
        return 0;
    }
    for (int number = 0; number < FILES; number++) {
        size_t existing_size;

        if (!folder_file(folder, number, path, sizeof(path))) {
            return 0;
        }
        if (!read_whole(path, existing, sizeof(existing), &existing_size)) {
            if (free_number < 0) {
                free_number = number;
            }
            continue;
        }
        if (existing_size == size && memcmp(existing + GCI_HEADER, gci + GCI_HEADER, SAVE_BYTES) == 0) {
            skies_log(SKIES_LOG_INFO, MODULE, "--import-card: %s is already file %d", from, number + 1);
            return 0;
        }
    }
    if (free_number < 0) {
        skies_log(SKIES_LOG_WARNING, MODULE, "--import-card: no free file for %s (%d saves)", from, FILES);
        return 0;
    }
    memcpy(gci, GAME, 4);
    memset(gci + GCI_NAME, 0, CARD_FILENAME_MAX);
    snprintf((char *)gci + GCI_NAME, CARD_FILENAME_MAX, SAVE_PREFIX "%03d", free_number);
    folder_file(folder, free_number, path, sizeof(path));
    FILE *file = fopen(path, "wb");
    if (file == NULL || fwrite(gci, 1, size, file) != size) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--import-card: cannot write %s", path);
        if (file != NULL) {
            fclose(file);
        }
        return 0;
    }
    fclose(file);
    skies_log(SKIES_LOG_INFO, MODULE, "--import-card: %s%s is now file %d (page %d)", from,
              european ? " (European)" : "", free_number + 1, free_number / SLOTS_PER_PAGE + 1);
    return 1;
}

typedef struct ImportList {
    char names[127][CARD_FILENAME_MAX + 1];
    int count;
} ImportList;

static void list_save(const char *name, void *user) {
    ImportList *list = user;

    if (save_number(name) >= 0 && list->count < 127) {
        snprintf(list->names[list->count++], CARD_FILENAME_MAX + 1, "%s", name);
    }
}

/* Called by CARDInit once aurora has opened slot A's folder (src/sdk/card.c), which
 * reopens the folder when this returns nonzero: the number of saves copied. */
int skies_save_files_import(void) {
    static uint8_t gci[GCI_BYTES + 1];
    static ImportList list;
    char folder[1100];
    size_t length;
    int copied = 0;

    if (import_path == NULL) {
        return 0;
    }
    if (aurora_card_get_path(GAME, AURORA_CARD_GCI_DIRECTORY, 0, folder, sizeof(folder)) == 0 || folder[0] == '\0') {
        skies_log(SKIES_LOG_ERROR, MODULE, "--import-card: slot A has no GCI folder");
        return 0;
    }
    length = strlen(import_path);
    if (length > 4 && (strcmp(import_path + length - 4, ".gci") == 0 || strcmp(import_path + length - 4, ".GCI") == 0)) {
        size_t size;

        if (!read_whole(import_path, gci, sizeof(gci), &size)) {
            skies_log(SKIES_LOG_ERROR, MODULE, "--import-card: cannot read %s", import_path);
            return 0;
        }
        copied = import_one(folder, gci, size, import_path);
    } else {
        static const char *const games[] = {GAME, EUROPEAN_GAME};
        int found = 0;

        for (size_t g = 0; g < sizeof(games) / sizeof(games[0]); g++) {
            list.count = 0;
            if (!aurora_card_raw_list(import_path, games[g], MAKER, list_save, &list)) {
                skies_log(SKIES_LOG_ERROR, MODULE, "--import-card: %s is not a memory card image aurora can read",
                          import_path);
                return copied;
            }
            for (int i = 0; i < list.count; i++) {
                size_t size =
                    aurora_card_raw_extract(import_path, games[g], MAKER, list.names[i], gci, sizeof(gci));

                copied += size != 0 && import_one(folder, gci, size, list.names[i]);
            }
            found += list.count;
        }
        skies_log(SKIES_LOG_INFO, MODULE, "--import-card: %d of %d saves on %s copied into %s", copied, found,
                  import_path, folder);
    }
    return copied;
}
