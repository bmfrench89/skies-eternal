/*
 * The game's side of the data tables in Lua (decision 0025, docs/game-tables.md):
 * --extract-tables, --verify-tables and --tables.
 *
 * The records come from the disc: the executable's tables from the DOL as the disc has
 * it (skies_retail_disc_bytes, before any table is applied), and the growth tables from
 * battle/first.lmt. Nothing read here is written anywhere but the player's own folder.
 *
 * --tables <dir> loads <dir>/retail/tables, and then the tables/ folder of each mod in the
 * scripts folder (in load order, with or without --tables), before the retail data loader
 * fills the game's data: the executable's changed tables go into the loader's copy of the DOL (so the swap
 * program and the host layouts see them as if the disc had them), and the file's into
 * growth_tables_load's copy of first.lmt before it converts it to host order. A table's
 * extra records (skies: mods), which the disc does not have, go to the loader's tails
 * (skies_retail_set_tail) and to the spare bytes after the file's copy.
 */

#include "platform.h"
#include "scripting.h"
#include "tables.h"
#include "../../formats/region_dol.h"

#include <dolphin/dvd.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::tables"

static char folder[1024];
static int enabled;
static SkiesTables *loaded;

/* The disc's files the tables read, whole, each read once. */
typedef struct DiscFile {
    const char *name;
    unsigned char *data;
    size_t length;
} DiscFile;

static DiscFile files[4];

static void report(int level, const char *message) {
    SkiesLogLevel levels[] = {SKIES_LOG_INFO, SKIES_LOG_WARNING, SKIES_LOG_ERROR};
    skies_log(levels[level < 0 || level > 2 ? 2 : level], MODULE, "%s", message);
}

static const char *plain_name(const char *name) { return name[0] == '/' ? name + 1 : name; }

static const DiscFile *disc_file(const char *name) {
    int slot;
    for (slot = 0; slot < (int)(sizeof(files) / sizeof(files[0])) && files[slot].name != NULL; slot++) {
        if (strcmp(files[slot].name, name) == 0) {
            return &files[slot];
        }
    }
    if (slot == (int)(sizeof(files) / sizeof(files[0]))) {
        return NULL;
    }
    {
        char path[256];
        s32 entry = DVDConvertPathToEntrynum(name);
        if (entry < 0) {
            snprintf(path, sizeof(path), "/%s", plain_name(name));
            entry = DVDConvertPathToEntrynum(path);
        }
        files[slot].name = name;
        if (entry >= 0) {
            files[slot].data = skies_disc_read_whole(entry, &files[slot].length);
        }
        if (files[slot].data == NULL) {
            skies_log(SKIES_LOG_ERROR, MODULE, "cannot read %s from the disc", name);
        }
    }
    return &files[slot];
}

static const unsigned char *disc_records(void *context, const SkiesTableDef *table) {
    size_t size = (size_t)table->record_size * table->count;
    (void)context;
    if (table->source == SKIES_TABLE_FROM_DOL) {
        return skies_retail_disc_bytes(table->address, (unsigned int)size);
    }
    {
        const DiscFile *file = disc_file(table->file);
        if (file == NULL || file->data == NULL || file->length != table->file_size ||
            (size_t)table->address + size > file->length) {
            if (file != NULL && file->data != NULL) {
                skies_log(SKIES_LOG_ERROR, MODULE, "%s is %u bytes on this disc, not the %u the tables expect",
                          table->file, (unsigned)file->length, table->file_size);
            }
            return NULL;
        }
        return file->data + table->address;
    }
}

static const char *disc_text(void *context, unsigned int address) {
    static char text[512];
    (void)context;
    for (unsigned int n = 0; n + 1 < sizeof(text); n++) {
        const unsigned char *p = skies_retail_disc_bytes(address + n, 1);
        if (p == NULL) {
            return NULL;
        }
        text[n] = (char)*p;
        if (*p == 0) {
            return text;
        }
    }
    text[sizeof(text) - 1] = 0;
    return text;
}

static const unsigned char *disc_bytes(void *context, unsigned int address, unsigned int size) {
    (void)context;
    return skies_retail_disc_bytes(address, size);
}

static const SkiesTablesSource source = {disc_records, disc_text, NULL, disc_bytes};

const SkiesTablesSource *skies_tables_game_source(void) { return &source; }

static void root_of(const char *dir, char *out, size_t size) { snprintf(out, size, "%s/retail", dir); }

int skies_extract_tables(const char *dir) {
    char root[1100];
    skies_script_set_reporter(report);
    root_of(dir, root, sizeof(root));
    return skies_tables_extract(&source, root);
}

int skies_verify_tables(const char *dir) {
    char root[1100];
    skies_script_set_reporter(report);
    root_of(dir, root, sizeof(root));
    return skies_tables_verify(&source, root);
}

void skies_tables_configure(const char *dir) {
    snprintf(folder, sizeof(folder), "%s", dir);
    enabled = 1;
}

/* The scripts folder's mods that carry tables (mods/<mod>/tables), in load order. */
static char mod_folders[SKIES_SCRIPT_MODS_MAX][1200];
static char mod_labels[SKIES_SCRIPT_MODS_MAX][128];

static int mods_with_tables(void) {
    char names[SKIES_SCRIPT_MODS_MAX][64];
    const char *scripts = skies_scripts_folder();
    int count, found = 0;
    if (scripts == NULL) {
        return 0;
    }
    count = skies_script_mods(scripts, names, SKIES_SCRIPT_MODS_MAX);
    for (int m = 0; m < count; m++) {
        snprintf(mod_folders[found], sizeof(mod_folders[found]), "%s/mods/%s/tables", scripts, names[m]);
        if (!skies_script_is_folder(mod_folders[found])) {
            continue;
        }
        snprintf(mod_labels[found], sizeof(mod_labels[found]), "mods/%s/tables", names[m]);
        found++;
    }
    return found;
}

static uint32_t disc_word(unsigned int address) {
    const unsigned char *p = skies_retail_disc_bytes(address, 4);
    return p != NULL ? (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3] : 0;
}

/*
 * The bytes a description at `address` may fill on the disc: its own text, its NUL and the
 * zeros after it, up to the next text (or the next a description list points at, in case
 * that one is empty), at most 1024. Mods for the console rewrite descriptions in place, so
 * the texts and the lists that point at them stay where they were; here a text that does
 * not fit goes into the extension block instead (apply_descriptions).
 */
static unsigned int description_room(unsigned int address) {
    unsigned int next = UINT32_MAX, n = 0;
    for (int i = 0; i < skies_tables_count(); i++) {
        const SkiesTableDef *table = skies_tables_def(i);
        for (int t = 0; t < table->text_count; t++) {
            for (unsigned r = 0; r < table->count; r++) {
                uint32_t other = disc_word(table->texts[t].address + 4u * r);
                if (other > address && other < next) {
                    next = other;
                }
            }
        }
    }
    while (n < 1024 && address + n < next) {
        const unsigned char *p = skies_retail_disc_bytes(address + n, 1);
        if (p == NULL || (n > 0 && p[0] != 0 && p[-1] == 0)) {
            break;
        }
        n++;
    }
    return n;
}

/* Whether another record's list points at the disc text at `address` and keeps a text
 * other than `text` (the disc's, or a file's that differs). */
static int shared_with_another(int i, int t, unsigned r, uint32_t address, const char *text) {
    for (int j = 0; j < skies_tables_count(); j++) {
        const SkiesTableDef *other = skies_tables_def(j);
        for (int u = 0; u < other->text_count; u++) {
            for (unsigned k = 0; k < other->count; k++) {
                const char *theirs = skies_tables_description(loaded, j, u, k);
                if ((j != i || u != t || k != r) && disc_word(other->texts[u].address + 4u * k) == address &&
                    (theirs == NULL || strcmp(theirs, text) != 0)) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

static void put_word(unsigned char *p, uint32_t value) {
    p[0] = (unsigned char)(value >> 24);
    p[1] = (unsigned char)(value >> 16);
    p[2] = (unsigned char)(value >> 8);
    p[3] = (unsigned char)value;
}

/*
 * Writes the files' descriptions into `dol`; returns how many. A text goes over the disc's,
 * in place, when it fits there and no other record shows the disc's text; otherwise
 * (skies: mods) into the extension block (region_text.c), and the record's pointer word in
 * the list points at it, so a description may be any length and two records that shared a
 * text on the disc each keep their own.
 */
static int apply_descriptions(unsigned char *dol, unsigned int dol_size) {
    int written = 0, moved = 0, extra = 0;
    for (int i = 0; i < skies_tables_count(); i++) {
        const SkiesTableDef *table = skies_tables_def(i);
        for (int t = 0; t < table->text_count; t++) {
            for (unsigned r = 0; r < table->count + table->extra; r++) {
                const char *text = skies_tables_description(loaded, i, t, r);
                uint32_t address, guest;
                unsigned int room;
                size_t length;
                long offset, word;
                if (text == NULL) {
                    continue;
                }
                if (r >= table->count) {
                    /* skies: mods. An extra record's text (docs/new-moves.md part 2): the disc has
                     * no word for it, so the text goes into the extension block and its word into
                     * the list's tail, which starts at the list's retail end (texts[t].address is
                     * record 0's word, so the end is count words on). */
                    unsigned int end = table->texts[t].address + 4u * table->count;
                    unsigned char be[4];
                    if (skies_retail_tail_size(end) == 0) {
                        skies_log(SKIES_LOG_ERROR, MODULE, "%s record %u: its %s list has no tail at 0x%08X; left out",
                                  table->name, r, table->texts[t].field, end);
                        continue;
                    }
                    guest = skies_text_extension_append(text, (uint32_t)strlen(text));
                    put_word(be, guest);
                    if (guest == 0 || !skies_retail_set_tail(end, 4u * (r - table->count), be, 4)) {
                        skies_log(SKIES_LOG_ERROR, MODULE, "%s record %u: its %s cannot be placed; left out",
                                  table->name, r, table->texts[t].field);
                        continue;
                    }
                    skies_log(SKIES_LOG_DEBUG, MODULE, "%s record %u (extra): its %s is at 0x%08X", table->name, r,
                              table->texts[t].field, guest);
                    written++;
                    extra++;
                    continue;
                }
                address = disc_word(table->texts[t].address + 4u * r);
                room = description_room(address);
                length = strlen(text);
                offset = room != 0 ? skies_retail_dol_offset(address, room) : -1;
                if (offset >= 0 && (unsigned long)offset + room <= dol_size && length + 1 <= room &&
                    !shared_with_another(i, t, r, address, text)) {
                    memset(dol + offset, 0, room);
                    memcpy(dol + offset, text, length);
                    written++;
                    continue;
                }
                word = skies_retail_dol_offset(table->texts[t].address + 4u * r, 4);
                guest = word >= 0 && (unsigned long)word + 4 <= dol_size
                            ? skies_text_extension_append(text, (uint32_t)length)
                            : 0;
                if (guest == 0) {
                    skies_log(SKIES_LOG_ERROR, MODULE, "%s record %u: its %s cannot be placed; kept the disc's",
                              table->name, r, table->texts[t].field);
                    continue;
                }
                put_word(dol + word, guest);
                skies_log(SKIES_LOG_DEBUG, MODULE, "%s record %u: its %s (%u bytes) is at 0x%08X", table->name, r,
                          table->texts[t].field, (unsigned)length, guest);
                written++;
                moved++;
            }
        }
    }
    if (moved > 0) {
        skies_log(SKIES_LOG_INFO, MODULE, "%d descriptions longer than the disc's room, or shared on the disc, are in "
                  "the text extension block", moved);
    }
    if (extra > 0) {
        skies_log(SKIES_LOG_INFO, MODULE, "%d descriptions of extra records are in the text extension block", extra);
    }
    return written;
}

int skies_tables_apply_dol(unsigned char *dol, unsigned int dol_size) {
    const char *folders[SKIES_SCRIPT_MODS_MAX], *labels[SKIES_SCRIPT_MODS_MAX];
    char root[1100];
    int changed = 0, texts, mods;

    skies_script_set_reporter(report);
    mods = mods_with_tables();
    if (!enabled && mods == 0) {
        return 1;
    }
    for (int m = 0; m < mods; m++) {
        folders[m] = mod_folders[m];
        labels[m] = mod_labels[m];
    }
    root_of(folder, root, sizeof(root));
    loaded = skies_tables_load_with_mods(&source, enabled ? root : NULL, folders, labels, mods);
    if (loaded == NULL) {
        return 0;
    }
    for (int i = 0; i < skies_tables_count(); i++) {
        const SkiesTableDef *table = skies_tables_def(i);
        int differs = 0;
        const unsigned char *records = skies_tables_records(loaded, i, &differs);
        unsigned int size = table->record_size * table->count;
        long offset;
        if (table->source != SKIES_TABLE_FROM_DOL || !differs) {
            continue;
        }
        offset = skies_retail_dol_offset(table->address, size);
        if (offset < 0 || (unsigned long)offset + size > dol_size) {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s at 0x%08X is not in the executable's data", table->name,
                      table->address);
            return 0;
        }
        memcpy(dol + offset, records, size);
        /* skies: mods. The extra records (docs/new-moves.md part 2) go to the table's tail,
         * which starts where its symbol's bytes end. The moves' symbol has 4 bytes more than
         * its records, so the first extra record starts in the executable's own bytes. */
        if (table->extra > 0) {
            unsigned int length = table->extra * table->record_size;
            unsigned int inside = table->tail < length ? table->tail : length;
            if ((unsigned long)offset + size + inside > dol_size ||
                !skies_retail_set_tail(table->address + size + inside, 0, records + size + inside, length - inside)) {
                skies_log(SKIES_LOG_ERROR, MODULE, "%s: no tail at 0x%08X for its %u extra records; they stay empty",
                          table->name, table->address + size + inside, table->extra);
            } else {
                memcpy(dol + offset + size, records + size, inside);
            }
        }
        changed++;
    }
    texts = apply_descriptions(dol, dol_size);
    skies_log(SKIES_LOG_INFO, MODULE, "%s%s%s: %d of the executable's tables changed, and %d descriptions",
              enabled ? "--tables " : "", enabled ? folder : "",
              mods > 0 ? (enabled ? " and the mods" : "the mods' tables") : "", changed, texts);
    return 1;
}

void skies_tables_apply_file(const char *name, unsigned char *data, unsigned int length) {
    if (loaded == NULL) {
        return;
    }
    for (int i = 0; i < skies_tables_count(); i++) {
        const SkiesTableDef *table = skies_tables_def(i);
        int differs = 0;
        const unsigned char *records = skies_tables_records(loaded, i, &differs);
        unsigned int size = table->record_size * table->count;
        if (table->source != SKIES_TABLE_FROM_FILE || !differs ||
            strcmp(plain_name(table->file), plain_name(name)) != 0) {
            continue;
        }
        if (table->address + size > length) {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s: %s is shorter than the table; not applied", table->name, name);
            continue;
        }
        memcpy(data + table->address, records, size);
        /* skies: mods. The extra records go after the file's own, when the caller's copy has
         * room for them (growth_tables_load's copy of first.lmt has 4 bytes after the file). */
        if (table->extra > 0) {
            unsigned int extra = table->record_size * table->extra;
            if (table->address + size + extra <= length) {
                memcpy(data + table->address + size, records + size, extra);
            } else {
                skies_log(SKIES_LOG_WARNING, MODULE, "%s: %s has no room for its %u extra records; left out",
                          table->name, name, table->extra);
            }
        }
        skies_log(SKIES_LOG_INFO, MODULE, "%s: applied to %s", table->name, name);
    }
}
