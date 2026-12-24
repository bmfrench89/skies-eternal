#ifndef SKIES_MENU_PAGE_H
#define SKIES_MENU_PAGE_H

/*
 * A field-menu screen record: one of the 22 0x78-byte records of menu_page_records, in
 * retail layout. field_menu_select_screen_record makes one the current screen's: it
 * stores the record's address in the holder that the root task field_menu_root keeps in
 * its slot 0, and the screens read it back through MENU_PAGE().
 * field_menu_clear_page_records clears words 0..20 (the five cursors and +0x50) of every
 * record and keeps the rest.
 *
 * Evidence: every screen steps its cursors with menu_mask_next_enabled(enabled, direction,
 * selected, 0, limit) at +0x04/+0x0C, +0x14/+0x1C, +0x24/+0x2C and +0x44/+0x4C, after
 * copying the selection to the word that follows it (the previous entry);
 * menu_record_set_five_flags writes the first word; the screens' state machines switch on
 * +0x6C; field_menu_draw_backdrop (0x80195F9C)
 * moves +0x74 by a fifteenth of menu_page_pulse_direction a frame and turns back at 0 and 1, and the
 * menu nodes copy it into their draw state.
 */

#include "task.h"

/* One list cursor of a screen. */
typedef struct MenuListCursor {
    unsigned int flags;     /* cursor 0's: the five option bits menu_record_set_five_flags sets;
                               no screen reads the others' */
    int selected;           /* the selected entry */
    int previous;           /* the entry selected before the last move */
    unsigned int enabled;   /* bit n set: entry n can be selected (menu_mask_next_enabled) */
} MenuListCursor;

typedef struct MenuPageRecord {
    MenuListCursor lists[5];                /* +0x00, 0x10 each */
    unsigned char unknown_50[0x6C - 0x50];
    int mode;                               /* the screen's state; its state machine switches on it */
    int step;                               /* a step counter within a mode (the card screen's) */
    float pulse;                            /* 0 .. 1 and back, moved each frame by the backdrop draw */
} MenuPageRecord;

_Static_assert(sizeof(MenuListCursor) == 0x10, "a list cursor is 0x10 bytes");
_Static_assert(__builtin_offsetof(MenuPageRecord, lists[4].enabled) == 0x4C, "cursor 4's mask is retail +0x4C");
_Static_assert(__builtin_offsetof(MenuPageRecord, mode) == 0x6C, "the mode is retail +0x6C");
_Static_assert(__builtin_offsetof(MenuPageRecord, pulse) == 0x74, "the pulse is retail +0x74");
_Static_assert(sizeof(MenuPageRecord) == 0x78, "a screen record is 0x78 bytes");

/* The current screen's record: the word of the holder in field_menu_root's slot 0. */
#define MENU_PAGE() (*(MenuPageRecord **)((SkiesTask *)(void *)field_menu_root)->slots[0])
/* The same, as a byte pointer, for the readers not yet written as members. */
#define MENU_PAGE_BYTES() (*(unsigned char **)((SkiesTask *)(void *)field_menu_root)->slots[0])

#endif
