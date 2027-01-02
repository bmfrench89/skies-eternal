/*
 * The companion's book: names and the inventory for the second screen (companion_book.h). It only
 * reads the game: the inventory's cells, the records' names and the menu's descriptions, which the
 * language's text has already replaced where the game keeps them in tables.
 */

#include "companion_book.h"

#include "platform.h"

#include "../../game/include/battle_party.h"
#include "../../game/include/crew_record.h"
#include "../../game/include/game_progress.h"
#include "../../game/include/guest.h"
#include "../language/language.h"

#include <string.h>

extern CrewRecord crew_records[];
extern char *const save_place_names[];        /* the save list's place names, by save location */
uint32_t item_description_text(int32_t id);   /* src/game/system/party_data.c: a guest address, or 0 */
const char *skies_worldmap_place_name(int i); /* src/game/field/world_map_screen.c */

static CompanionBook book;
static uint32_t book_seq;
static uint64_t book_key; /* what the book was written from */

/* A cell's state as a save location (worldmap_region_code_at_player's table; 15 reads as 12's). */
static const signed char region_codes[COMPANION_REGIONS] = {0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43,
                                                            0x44, 0x45, 0x46, 0x47, 0x4A, 0x49, 0x48, 0x4A};

const char *skies_companion_region_name(int state) { return save_place_names[region_codes[state & 15]]; }

/* Whether the text holds a code of the Chinese translation's own font, from 0x8890 on, which stands
 * for no character anybody has told (skies_language_unicode, language.h). */
static int is_untold(const char *text, size_t length) {
    size_t i;
    for (i = 0; i + 1 < length && text[i] != 0; i++) {
        const unsigned int lead = (unsigned char)text[i], code = lead << 8 | (unsigned char)text[i + 1];
        if ((lead >= 0x81 && lead <= 0x9F) || lead >= 0xE0) {
            if (code >= 0x8890) {
                return 1;
            }
            i++;
        }
    }
    return 0;
}

void skies_companion_text(char *out, size_t size, const char *text, size_t length) {
    size_t from, to = 0;
    if (text != NULL && skies_language_chinese() && is_untold(text, length)) {
        text = NULL; /* left out: as Shift JIS it would read as other words */
    }
    for (from = 0; text != NULL && from < length && text[from] != 0 && to + 1 < size; from++) {
        const unsigned char c = (unsigned char)text[from];
        if (c == '\n') {
            if (to > 0 && out[to - 1] != ' ') {
                out[to++] = ' ';
            }
        } else if (c >= 0x20 && c != 0x7F) {
            out[to++] = (char)c;
        }
    }
    memset(out + to, 0, size - to);
}

void skies_companion_write_begin(uint32_t *seq) {
    __atomic_store_n(seq, *seq + 1, __ATOMIC_RELAXED);
    __atomic_thread_fence(__ATOMIC_RELEASE);
}

void skies_companion_write_end(uint32_t *seq) {
    __atomic_thread_fence(__ATOMIC_RELEASE);
    __atomic_store_n(seq, *seq + 1, __ATOMIC_RELEASE);
}

int skies_companion_copy(void *out, const void *block, size_t size, const uint32_t *seq) {
    int tries;
    for (tries = 0; tries < 64; tries++) {
        const uint32_t before = __atomic_load_n(seq, __ATOMIC_ACQUIRE);
        if (before & 1u) {
            continue;
        }
        memcpy(out, block, size);
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        if (__atomic_load_n(seq, __ATOMIC_RELAXED) == before) {
            return 1;
        }
    }
    return 0;
}

static uint64_t hash(uint64_t h, const void *data, size_t size) {
    const unsigned char *bytes = data;
    size_t i;
    for (i = 0; i < size; i++) {
        h = (h ^ bytes[i]) * 0x100000001B3ull;
    }
    return h;
}

/* The inventory's lists in the menu's order, by the kinds of skies_edit_kind_first. */
static const struct {
    const InventoryCell *cells;
    int count;
} lists[SKIES_EDIT_KINDS] = {
    {game_progress.cells_354, 80}, {game_progress.cells_494, 80}, {game_progress.cells_5D4, 80},
    {game_progress.cells_714, 80}, {game_progress.cells_854, 80}, {game_progress.cells_A0C, 40},
    {game_progress.cells_AAC, 40}, {game_progress.cells_994, 30},
};

/* The battle's party record: on foot a battle spends from its own copy of the usable items, which the
 * game takes back as it ends (battle_phase_victory_results). */
extern BattleParty *party_spirit;
_Static_assert(sizeof(BattleItem) == sizeof(InventoryCell), "the two copies' cells are alike");

static void write_items(int battle) {
    int kind, i, count = 0;
    for (kind = 0; kind < SKIES_EDIT_KINDS; kind++) {
        const int first = skies_edit_kind_first(kind), end = first + skies_edit_kind_count(kind);
        for (i = 0; i < lists[kind].count; i++) {
            const InventoryCell *cell = battle && lists[kind].cells == game_progress.cells_714
                                            ? (const InventoryCell *)&party_spirit->items[i]
                                            : &lists[kind].cells[i];
            CompanionItem *item = &book.items[count];
            const char *name;
            uint32_t text;
            if (cell->count <= 0 || cell->id < first || cell->id >= end ||
                (name = skies_edit_item_name(kind, cell->id)) == NULL) {
                continue;
            }
            memset(item, 0, sizeof(*item));
            item->id = cell->id;
            item->held = cell->count;
            item->kind = (uint8_t)kind;
            item->in_use = (uint8_t)skies_edit_item_in_use(kind, cell->id);
            skies_companion_text(item->name, sizeof(item->name), name, sizeof(item->name));
            text = item_description_text(cell->id);
            skies_companion_text(item->text, sizeof(item->text), text != 0 ? (const char *)HOST(text) : NULL, 256);
            count++;
        }
    }
    book.item_count = count;
}

uint32_t skies_companion_book_update(int battle) {
    uint64_t key = 0xCBF29CE484222325ull;
    int i;
    /* The eight lists follow one another in the game's progress. */
    key = hash(key, game_progress.cells_354, sizeof(InventoryCell) * (5 * 80 + 30 + 2 * 40));
    if (party_spirit == NULL) {
        battle = 0;
    }
    if (battle) {
        key = hash(key, party_spirit->items, sizeof(party_spirit->items));
    }
    key = hash(key, game_progress.ship_parts, sizeof(game_progress.ship_parts));
    key = hash(key, game_progress.ship_items_158A, sizeof(game_progress.ship_items_158A));
    key = hash(key, game_progress.party, sizeof(game_progress.party));
    for (i = 0; i < 6; i++) {
        key = hash(key, &game_progress.characters[i].weapon, 3 * sizeof(short)); /* and the armor and accessory */
    }
    if (key == book_key && book.count != 0) {
        return book.count;
    }
    skies_companion_write_begin(&book_seq);
    for (i = 0; i < COMPANION_REGIONS; i++) {
        skies_companion_text(book.regions[i], sizeof(book.regions[i]), skies_companion_region_name(i),
                             sizeof(book.regions[i]));
    }
    for (i = 0; i < COMPANION_PLACES; i++) {
        skies_companion_text(book.places[i], sizeof(book.places[i]), skies_worldmap_place_name(i),
                             sizeof(book.places[i]));
    }
    for (i = 0; i < COMPANION_CREW; i++) {
        skies_companion_text(book.crew[i], sizeof(book.crew[i]), skies_language_string(crew_records[i].name),
                             sizeof(book.crew[i]));
    }
    write_items(battle);
    book_key = key;
    book.count++;
    skies_companion_write_end(&book_seq);
    return book.count;
}

int skies_companion_book_read(CompanionBook *out) {
    return skies_companion_copy(out, &book, sizeof(book), &book_seq) && out->count != 0;
}
