/*
 * The memory-card menu's shared payload at its retail layout (decision 0016). The menu
 * is a task (task_create_after_parent with callback card_menu_task, created by card_menu_open_to_save to save and
 * card_menu_open_to_load to load); its slot 0 (host +0x28, task.h) holds a 0x270-byte heap block
 * (arena_allocate_counted_flagged_list0(1, 0x270)) that its 33 state handlers (card_menu_states) and their helpers
 * read by retail offset. The decomp's views declared 8-byte pointers from +0x204 on,
 * which moved every later field (card_menu_choose_channel read the channel results +0x25C/+0x260 at
 * host +0x264/+0x268, past the descriptor) and ran past the block. It keeps retail
 * layout:
 *   +0x00 u8  how it was opened (1 from the title screen)
 *   +0x01 u8  mode: 0 save, 1 load
 *   +0x04 u8  channel, +0x05/+0x06 u8 the file list's scroll and cursor row, +0x07 u8 slot,
 *   +0x08 u8  yes/no cursor, +0x09 u8 busy flag,
 *   +0x0A u8  loaded flag, +0x0C s32 counter
 *   +0x10 u16 the location the save records (card_menu_open_to_save's argument), +0x12 u16
 *   +0x14 s32 slots found, +0x18 f32, +0x1C f32 progress
 *   +0x20 seven slot records of 0x2C bytes (memory_card_scan_slot fills them from the card)
 *   +0x1D8 the slot record of the save being written (card_menu_build_save_image)
 *   +0x204 .. +0x24C guest addresses: a loaded file, the backdrop task, sixteen
 *          display tasks and the card scan task. A display task (save_display_create_task,
 *          save_display_create_sibling_task, save_display_create_titled_box_task, save_display_create_choice_box_task, save_display_create_three_item_task) keeps a 0x58-byte block
 *          in slot 0 and its 0x6C-byte panel record in slot 1, retail +0x28, which the
 *          units read as `value_28` and the panel helpers panel_record_set_animation_state, panel_record_start_if_target_changed and
 *          panel_record_start_transition take; on the host slot 1 is at +0x30
 *   +0x250 s32 scan complete, +0x258 the transfer descriptor (card_transfer_descriptor), a guest
 *          address, +0x25C s32 result per channel, +0x264 s32 bytes transferred at the
 *          start, +0x268 s32 write phase, +0x26C u8
 * Port rule: preserve retail ABI and data assumptions; Decision 0008 (guest
 * addresses) and Decision 0009 (task header).
 */

#ifndef SKIES_OVERRIDE_CARD_MENU_H
#define SKIES_OVERRIDE_CARD_MENU_H

#include "guest.h"
#include "task.h"

/* When a save was written: date_stamp_now's stamp without its last byte. The save keeps it
 * in its header at +0x31F2 (save_buffer_prepare_write); src/features/saves/save_files.c
 * reads it there to find the newest save. */
typedef struct CardMenuDate {
    unsigned short year;
    unsigned char month;            /* 1 to 12 */
    unsigned char day;
    unsigned char hours;
    unsigned char minutes;
    unsigned char seconds;
    unsigned char day_of_week;
} CardMenuDate;

/* One save slot as the menu lists it (memory_card_scan_slot, card_menu_build_save_image). */
typedef struct CardMenuSlot {
    int status_00;              /* 1 a save, 2 damaged, 0 empty */
    unsigned short value_04;    /* script_byte_variables[0x32] at the save */
    unsigned short location_06; /* the menu's +0x10 at the save */
    unsigned int time_08;       /* play time in seconds */
    short level_0C;
    unsigned char party_0E[4];
    CardMenuDate saved_12;          /* when it was saved (card_menu_file_list_entry picks the newest) */
    unsigned short route_1A;        /* skies: the save's route (image +0x16B0), unused by retail:
                                     * the list names a route a mod adds as the mod does
                                     * (skies_save_place_name) */
    unsigned char pad_1C[0x10];
} CardMenuSlot;

typedef struct CardMenu {
    unsigned char opened_00;        /* how it was opened: 1 from the title screen */
    unsigned char mode_01;          /* 0 save, 1 load */
    unsigned char unknown_02;
    unsigned char unknown_03;
    unsigned char channel_04;       /* the memory card slot */
    unsigned char list_cursor_05;   /* the cursor's row among the file list's three visible rows, 0 to 2
                                     * (card_menu_move_slot_cursor's `selection`) */
    unsigned char list_first_06;    /* the file list's first visible slot, 0 to 4 (its `first`) */
    unsigned char slot_07;          /* the save slot */
    unsigned char cursor_08;        /* the yes/no cursor */
    unsigned char busy_09;
    unsigned char loaded_0A;
    unsigned char unknown_0B;
    int counter_0C;
    unsigned short location_10;
    unsigned short value_12;
    int count_14;
    float value_18;
    float progress_1C;
    CardMenuSlot slots_20[7];
    unsigned char pad_154[0x1D8 - 0x154];
    CardMenuSlot work_1D8;
    GuestPtr file_204;              /* card_menu_load_location_file: a file file_load_whole loaded */
    GuestPtr backdrop_208;          /* save_display_backdrop_create's task */
    GuestPtr displays_20C[16];      /* display tasks; read their slot 0 */
    GuestPtr scan_24C;              /* memory_card_create_scan_task's task */
    int complete_250;
    unsigned char pad_254[4];
    GuestPtr descriptor_258;        /* card_transfer_descriptor (save_buffer_prepare_write, memory_card_start_read) */
    int result_25C[2];              /* by channel */
    int transferred_264;
    int phase_268;
    unsigned char byte_26C;
    unsigned char pad_26D[3];
} CardMenu;

_Static_assert(__builtin_offsetof(CardMenu, counter_0C) == 0x0C, "the counter is retail +0x0C");
_Static_assert(__builtin_offsetof(CardMenu, slots_20) == 0x20, "the slot records start at retail +0x20");
_Static_assert(sizeof(CardMenuSlot) == 0x2C, "a slot record is 0x2C bytes");
_Static_assert(__builtin_offsetof(CardMenuSlot, saved_12) == 0x12, "the save date is +0x12 of a slot record");
_Static_assert(__builtin_offsetof(CardMenuSlot, route_1A) == 0x1A, "the route rides in the record's unused +0x1A");
_Static_assert(sizeof(CardMenuDate) == 8, "the save date is 8 bytes");
_Static_assert(__builtin_offsetof(CardMenu, work_1D8) == 0x1D8, "the work record is retail +0x1D8");
_Static_assert(__builtin_offsetof(CardMenu, displays_20C) == 0x20C, "display 0 is retail +0x20C");
_Static_assert(__builtin_offsetof(CardMenu, scan_24C) == 0x24C, "the scan task is retail +0x24C");
_Static_assert(__builtin_offsetof(CardMenu, descriptor_258) == 0x258, "the descriptor is retail +0x258");
_Static_assert(__builtin_offsetof(CardMenu, result_25C) == 0x25C, "the results are retail +0x25C");
_Static_assert(__builtin_offsetof(CardMenu, phase_268) == 0x268, "the write phase is retail +0x268");
_Static_assert(sizeof(CardMenu) <= 0x270, "the card menu payload is 0x270 bytes");

/* The menu task's payload (slot 0, retail +0x24) and its image to save (slot 1, retail
 * +0x28: card_menu_build_save_image's 0x3200-byte block). */
#define CARD_MENU(task) ((CardMenu *)((SkiesTask *)(task))->slots[0])
#define CARD_MENU_IMAGE(task) ((unsigned char *)((SkiesTask *)(task))->slots[1])
/* Display task k, and its panel record (its slot 1, retail +0x28), which the units hand
 * to the panel helpers (panel_record_set_animation_state, panel_record_start_if_target_changed, panel_record_start_transition). */
#define CARD_MENU_DISPLAY(menu, k) ((SkiesTask *)HOST((menu)->displays_20C[k]))
#define CARD_MENU_DISPLAY_VALUE(menu, k) (CARD_MENU_DISPLAY(menu, k)->slots[1])

#endif
