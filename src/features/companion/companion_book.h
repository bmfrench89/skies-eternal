/*
 * The companion's book (fork feature, companion.c): the names and the inventory that the second
 * screen shows, in the game's language. They change seldom, so they stand beside the snapshot,
 * whose `book` count says when to read them again. The Java side reads the same offsets
 * (CompanionState.java); a change to one is a change to both and to SKIES_COMPANION_VERSION.
 */
#ifndef SKIES_COMPANION_BOOK_H
#define SKIES_COMPANION_BOOK_H

#include <stddef.h>
#include <stdint.h>

#define COMPANION_PLACE_LENGTH 28
#define COMPANION_REGIONS 16 /* the states of the world map's cells */
#define COMPANION_PLACES 29  /* the places the world map can mark */
#define COMPANION_CREW 22
#define COMPANION_ITEMS 510  /* every cell of the eight inventory lists */

typedef struct CompanionItem {
    int16_t id;     /* 0 */
    int16_t held;   /* 2: with what the party wears and the ship has fitted */
    uint8_t kind;   /* 4: weapons, armor, accessories, items, key items, cannons, ship accessories, ship items */
    uint8_t in_use; /* 5: how many of them are worn or fitted */
    uint8_t pad[2];
    char name[24];  /* 8 */
    char text[96];  /* 32: the menu's description, on one line */
} CompanionItem;    /* 128 */

typedef struct CompanionBook {
    uint32_t count;     /* 0: the snapshot's `book` it belongs to; 0 until there is one */
    int32_t item_count; /* 4 */
    char regions[COMPANION_REGIONS][COMPANION_PLACE_LENGTH]; /* 8 */
    char places[COMPANION_PLACES][COMPANION_PLACE_LENGTH];   /* 456 */
    char crew[COMPANION_CREW][20];                           /* 1268 */
    CompanionItem items[COMPANION_ITEMS];                    /* 1708 */
} CompanionBook;

_Static_assert(sizeof(CompanionItem) == 128, "CompanionItem is 128 bytes");
_Static_assert(offsetof(CompanionItem, name) == 8, "name at 8");
_Static_assert(offsetof(CompanionItem, text) == 32, "text at 32");
_Static_assert(offsetof(CompanionBook, regions) == 8, "regions at 8");
_Static_assert(offsetof(CompanionBook, places) == 456, "places at 456");
_Static_assert(offsetof(CompanionBook, crew) == 1268, "crew at 1268");
_Static_assert(offsetof(CompanionBook, items) == 1708, "items at 1708");

/* A NUL-ended copy of a game text in the game's own encoding (Windows-1252, or the Japanese
 * disc's Shift JIS), read up to `length` bytes and cut to `size`; line breaks become spaces and
 * other control codes are dropped. NULL gives an empty one. */
void skies_companion_text(char *out, size_t size, const char *text, size_t length);

/* Game thread, once a frame while a game is under way: writes the book again when the inventory or
 * the equipment has changed. Returns its count. */
uint32_t skies_companion_book_update(int battle);

/* A whole copy of the book, from any thread; 0 when there is none yet or none could be taken. */
int skies_companion_book_read(CompanionBook *out);

/* The save list's name of world-map cell state `state` (0 to 15), or NULL. */
const char *skies_companion_region_name(int state);

/* A block one thread writes and others copy whole without a lock: its count is odd while it is
 * written (the companion's snapshot, pictures and book). */
void skies_companion_write_begin(uint32_t *seq);
void skies_companion_write_end(uint32_t *seq);
int skies_companion_copy(void *out, const void *block, size_t size, const uint32_t *seq);

#endif
