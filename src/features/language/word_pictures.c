/*
 * The language's pictures with words that sit among a model file's other textures (language.h,
 * docs/language.md "Pictures inside a model"). Files that are nothing but such pictures are lent
 * whole (language.c); these have a map or a battle model around them, so only the picture is
 * taken, from the file of the language's disc that has it, over the US one in the loaded file:
 *
 * - The name beside an enemy's or a party member's health in battle: a 64x64 RGB5A3 texture in
 *   the battle model, portrait above and name below, named ts10CNNN (some of the US and European
 *   ones tse0CNNN) for the model bchara/mXNNN.mld, with C 1 for ma, 2 for mb and 3 for mg. The
 *   status window cuts the name out of it (status_window_draw_layout 0x8021C62C, the same code
 *   in the three executables). One tag serves the European disc's four languages.
 * - The table below: the ships' names in a ship battle, the world map's region names, the
 *   captions that name a ship or a person in a scene, and the like.
 *
 * Where the European disc has a picture a language, its file holds the four as
 * xxx_<value>tsNNNNNN (the value script byte 87 has: 0 English, 1 French, 2 Spanish, 3 German),
 * and the European game, which names the texture xxx_0tsNNNNNN in its models, puts the chosen
 * language's picture over that one as it registers the file (0x8022AD00, which calls 0x80229AD4).
 */

#include "language.h"

#include "disc_source.h"
#include "platform.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::language"

#define ENTRY_SIZE 0x2C
#define NAME_SIZE 0x20
#define IMAGE_HEADER 0x10 /* the GCIX chunk, whose index stays; the GVRT header follows */
#define WANTED_SIZE 24

/* The textures whose words differ on another disc, with a file that has each: compared over the
 * three discs' model files, 2026-12-14. `european` is the name on the European disc, after
 * "xxx_<value>", where that disc has one a language; NULL where it has the US picture. */
typedef struct {
    const char *name;
    const char *file;
    const char *european;
    int japanese;
} Picture;

static const Picture pictures[] = {
    /* Ship battles: the party's ships, then the enemy's (ship_shared_model_load's maps). */
    {"ts104000", "field/a501a.mld", NULL, 1},
    {"ts104001", "field/a500a.mld", NULL, 1},
    {"ts104002", "field/a513a.mld", NULL, 1},
    {"ts105000", "field/a554a.mld", "ts105000", 1},
    {"ts105001", "field/a553a.mld", "ts105001", 1},
    {"ts105002", "field/a501a.mld", "ts105002", 1},
    {"ts105003", "field/a556a.mld", "ts105003", 1},
    {"ts105004", "field/a504a.mld", "ts105004", 1},
    {"ts105005", "field/a543a.mld", "ts105005", 1},
    {"ts105006", "field/a567a.mld", "ts105006", 1},
    {"ts105007", "field/a566a.mld", "ts105007", 1},
    {"ts105008", "field/a544a.mld", "ts105008", 1},
    {"ts105009", "field/a520a.mld", "ts105009", 1},
    {"ts105010", "field/a521a.mld", "ts105010", 1},
    {"ts105011", "field/a507a.mld", NULL, 1},
    {"ts105012", "field/a509a.mld", "ts105012", 1},
    {"ts105013", "field/a514a.mld", "ts105013", 1},
    {"ts105014", "field/a540a.mld", "ts105014", 1},
    {"ts105016", "field/a522a.mld", NULL, 1},
    {"ts105017", "field/a530a.mld", NULL, 1},
    {"ts105018", "field/a545a.mld", NULL, 1},
    {"ts105021", "field/a503a.mld", "ts105021", 1},
    {"ts105022", "field/a559a.mld", "ts105022", 1},
    {"ts105023", "field/a500a.mld", "ts105023", 1},
    {"ts105024", "field/a506a.mld", NULL, 1},
    {"ts105025", "field/a515a.mld", NULL, 1},
    {"ts105026", "field/a531a.mld", NULL, 1},
    {"ts105027", "field/a535a.mld", NULL, 1},
    {"ts105028", "field/a547a.mld", NULL, 1},
    {"ts105029", "field/a524a.mld", NULL, 1},
    {"ts105030", "field/a537a.mld", "ts105030", 1},
    {"ts105031", "field/a538a.mld", "ts105031", 1},
    {"ts105032", "field/a523a.mld", NULL, 1},
    {"ts105035", "field/a513a.mld", NULL, 1},
    {"ts105036", "field/a527a.mld", "ts105036", 1},
    {"ts105037", "field/a532a.mld", NULL, 1},
    {"ts105038", "field/a519a.mld", "ts105038", 1},
    {"ts105040", "field/a580a.mld", NULL, 1},
    {"ts105041", "field/a581a.mld", NULL, 1},
    {"ts105044", "field/a525a.mld", "ts105044", 1},
    /* The world map's region names. */
    {"ts004011", "field/sekai200.mld", "ts004011", 1},
    {"ts004012", "field/sekai200.mld", "ts004012", 1},
    /* The scenes' captions: the admirals, the Empress and Enrique, the ships, the title's
     * demonstration. */
    {"ob1001", "field/a116dc02.mld", NULL, 1},
    {"ob1002", "field/a116dc02.mld", NULL, 1},
    {"ob1003", "field/a116dc02.mld", NULL, 1},
    {"ob1004", "field/a116dc02.mld", NULL, 1},
    {"ob1005", "field/a116dc02.mld", NULL, 1},
    {"ob1007", "field/a230ac09_efe.mld", NULL, 1},
    {"ob1008", "field/a230ac09_efe.mld", NULL, 1},
    {"ob1010", "field/a241ae19_efe.mld", NULL, 1},
    {"ob1011", "field/a241ae05_efe.mld", NULL, 1},
    {"ob1012", "field/a099af28.mld", NULL, 1},
    {"ob1013", "field/a249al08.mld", NULL, 1},
    {"ob1014", "field/a242ag23.mld", NULL, 1},
    {"ob1015", "field/a247ah25_efe.mld", NULL, 1},
    {"ob1016", "field/a507a.mld", NULL, 1},
    {"ob1017", "field/a216af01_efe.mld", NULL, 1},
    {"ob1018", "field/a205ab07.mld", NULL, 1},
    {"ob1019", "field/a205aj11.mld", NULL, 1},
    {"ob1020", "field/a099ah04.mld", NULL, 1},
    {"ob1021", "field/a213aa17.mld", NULL, 1},
    {"ob1022", "field/a299a00.mld", NULL, 1},
    /* The sonar's "rest". */
    {"sonar001", "field/a127b.mld", NULL, 1},
    {"sonar002", "field/a127b.mld", NULL, 1},
    {"sonar003", "field/a127b.mld", NULL, 1},
    {"sonar004", "field/a127b.mld", NULL, 1},
    {"td27a012", "field/sonar.mld", NULL, 1},
    /* The ending's last card, "Fin" and "Ende"; the Japanese one is English too. */
    {"ts009012", "ending/staff.mld", "ts9012", 0},
};

/* A picture of the language's disc, kept once read; `bytes` is NULL where the disc has none. */
typedef struct Kept {
    struct Kept *next;
    char name[NAME_SIZE + 1];
    uint8_t *bytes; /* from the GVRT header on */
    size_t size;
} Kept;

static Kept *kept;

static uint32_t be32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static uint32_t host32(const uint8_t *p) {
    uint32_t value;
    memcpy(&value, p, 4);
    return value;
}

/* A texture table entry's name, in lower case, ended. */
static void lower_name(char out[NAME_SIZE + 1], const uint8_t *entry) {
    int i;
    for (i = 0; i < NAME_SIZE && entry[i] != 0; i++) {
        out[i] = (char)tolower(entry[i]);
    }
    out[i] = 0;
}

/* The battle model (0 ma, 1 mb, 2 mg) times 1000 plus its number, from a name tag's name; -1
 * when `name` is no tag's. */
static int tag_of(const char *name) {
    if (strlen(name) != 8 || (strncmp(name, "ts10", 4) != 0 && strncmp(name, "tse0", 4) != 0) || name[4] < '1' ||
        name[4] > '3' || !isdigit((unsigned char)name[5]) || !isdigit((unsigned char)name[6]) ||
        !isdigit((unsigned char)name[7])) {
        return -1;
    }
    return (name[4] - '1') * 1000 + atoi(name + 5);
}

/* Where the language's disc has the picture for the US texture `name`: its file, and its name
 * there. Returns 0 when that disc has the US one. */
static int source_of(const char *name, char path[32], char wanted[WANTED_SIZE]) {
    const int tag = tag_of(name);
    size_t i;
    if (tag >= 0) {
        snprintf(path, 32, "bchara/m%c%03d.mld", "abg"[tag / 1000], tag % 1000);
        snprintf(wanted, WANTED_SIZE, "%s", name);
        return 1;
    }
    for (i = 0; i < sizeof(pictures) / sizeof(pictures[0]); i++) {
        const Picture *picture = &pictures[i];
        if (strcmp(picture->name, name) != 0) {
            continue;
        }
        snprintf(path, 32, "%s", picture->file);
        if (skies_language_japanese()) {
            snprintf(wanted, WANTED_SIZE, "%s", name);
            return picture->japanese;
        }
        if (picture->european == NULL) {
            return 0;
        }
        snprintf(wanted, WANTED_SIZE, "xxx_%d%s", skies_language_script_value(), picture->european);
        return 1;
    }
    return 0;
}

int skies_language_picture_file(const char *path) {
    size_t i;
    /* The battle models with a name tag: /bchara/ma000.mld to /bchara/mg999.mld. */
    if (skies_disc_same_text(path, "/bchara/m", 9) && path[9] != 0 && strchr("abgABG", path[9]) != NULL &&
        isdigit((unsigned char)path[10]) && isdigit((unsigned char)path[11]) && isdigit((unsigned char)path[12]) &&
        skies_disc_same_text(path + 13, ".mld", sizeof(".mld"))) {
        return 1;
    }
    for (i = 0; i < sizeof(pictures) / sizeof(pictures[0]); i++) {
        if (path[0] == '/' && skies_disc_same_text(path + 1, pictures[i].file, 32)) {
            return 1;
        }
    }
    return 0;
}

static int is_image(const uint8_t *image) {
    return memcmp(image, "GCIX", 4) == 0 && memcmp(image + IMAGE_HEADER, "GVRT", 4) == 0;
}

/* The image named `wanted` in the unpacked model `file`, as it is on the disc, or NULL. */
static const uint8_t *find_image(const uint8_t *file, size_t length, const char *wanted, size_t *image_size) {
    const int tag = tag_of(wanted);
    size_t table, at;
    uint32_t count, i;
    if (length < 0x14 || (table = be32(file + 0x10)) > length - 4) {
        return NULL;
    }
    count = be32(file + table);
    if (count > (length - table - 4) / ENTRY_SIZE) {
        return NULL;
    }
    at = table + 4 + (size_t)count * ENTRY_SIZE;
    while (at < length && file[at] == 0) {
        at++;
    }
    for (i = 0; i < count; i++) {
        const uint8_t *entry = file + table + 4 + i * ENTRY_SIZE;
        const uint32_t size = be32(entry + 0x28);
        char name[NAME_SIZE + 1];
        if (size > length - at) {
            return NULL;
        }
        lower_name(name, entry);
        if (size > 2 * IMAGE_HEADER && is_image(file + at) &&
            (strcmp(name, wanted) == 0 || (tag >= 0 && tag_of(name) == tag))) {
            *image_size = size;
            return file + at;
        }
        at += size;
    }
    return NULL;
}

const unsigned char *skies_language_name_tag(const unsigned char *file, size_t length, int member, size_t *size) {
    char wanted[WANTED_SIZE];
    snprintf(wanted, sizeof(wanted), "ts101%03d", member);
    return find_image(file, length, wanted, size);
}

static const Kept *language_picture(const char *name) {
    char path[32], wanted[WANTED_SIZE];
    size_t length = 0, plain_length = 0, size = 0;
    unsigned char *file, *plain;
    const uint8_t *image;
    SkiesDisc *disc;
    Kept *entry;

    for (entry = kept; entry != NULL; entry = entry->next) {
        if (strcmp(entry->name, name) == 0) {
            return entry;
        }
    }
    if (!source_of(name, path, wanted) || (entry = calloc(1, sizeof(*entry))) == NULL) {
        return NULL;
    }
    snprintf(entry->name, sizeof(entry->name), "%s", name);
    entry->next = kept;
    kept = entry;
    disc = skies_disc_get(skies_language_japanese() ? SKIES_DISC_JP : SKIES_DISC_EU);
    file = disc != NULL ? skies_disc_read(disc, path, &length) : NULL;
    if (file == NULL) {
        return entry;
    }
    plain = skies_aklz_unpack(file, length, &plain_length);
    if (plain != NULL) {
        free(file);
        file = plain;
        length = plain_length;
    }
    image = find_image(file, length, wanted, &size);
    if (image != NULL && (entry->bytes = malloc(size - IMAGE_HEADER)) != NULL) {
        entry->size = size - IMAGE_HEADER;
        memcpy(entry->bytes, image + IMAGE_HEADER, entry->size);
    }
    free(file);
    skies_log(SKIES_LOG_INFO, MODULE, "picture %s: %s", name,
              entry->bytes != NULL ? "the language's" : "none on the language's disc, the US one stays");
    return entry;
}

/* A European file's own choice: the chosen language's xxx_<value> picture over its xxx_0 one. */
static void choose_european(uint8_t *entries, uint8_t *images, uint32_t count, const char *name, uint8_t *image,
                            uint32_t size) {
    char wanted[NAME_SIZE + 1], other[NAME_SIZE + 1];
    uint32_t i;
    snprintf(wanted, sizeof(wanted), "%s", name);
    wanted[4] = (char)('0' + skies_language_script_value());
    for (i = 0; i < count; i++) {
        const uint32_t other_size = host32(entries + i * ENTRY_SIZE + 0x28);
        lower_name(other, entries + i * ENTRY_SIZE);
        if (strcmp(other, wanted) == 0 && other_size == size && images != image) {
            memcpy(image + IMAGE_HEADER, images + IMAGE_HEADER, size - IMAGE_HEADER);
            return;
        }
        images += other_size;
    }
}

/*
 * Game: draws the language's pictures with words over a model file's own as the file's textures
 *     are registered.
 * In: a model file whose texture table (+0x10: an offset to a count and 0x2C-byte entries, name
 *     and +0x28 size) is in host byte order and whose images, still as on the disc, follow the
 *     table's zero padding; the chosen language.
 * Out: none.
 * Side effects: overwrites the images of the pictures with words, from their GVRT header on; an
 *     entry keeps its size, which places the images after it. Reads each picture's file from the
 *     language's disc once and keeps the picture. Nothing in English.
 * Confirmed: the first battles and the first ship battle in ja and fr runs show the Japanese and
 *     European games' names (the battles' compared with Dolphin, 2026-12-14); every picture's
 *     size compared over the three discs.
 */
void skies_language_word_pictures(void *archive) {
    uint8_t *file = archive;
    uint8_t *entries, *images, *image;
    uint32_t count, i;

    if (!skies_language_active() || skies_language_is_mod()) { /* a mod brings its own files */
        return;
    }
    entries = file + host32(file + 0x10);
    count = host32(entries);
    entries += 4;
    images = entries + (size_t)count * ENTRY_SIZE;
    if (count == 0) {
        return;
    }
    while (*images == 0) {
        images++;
    }
    image = images;
    for (i = 0; i < count; i++) {
        const uint32_t size = host32(entries + i * ENTRY_SIZE + 0x28);
        char name[NAME_SIZE + 1];
        lower_name(name, entries + i * ENTRY_SIZE);
        if (size > 2 * IMAGE_HEADER && is_image(image)) {
            if (strncmp(name, "xxx_0", 5) == 0) {
                choose_european(entries, images, count, name, image, size);
            } else if (!skies_language_runs_from_its_disc()) {
                const Kept *picture = language_picture(name);
                if (picture != NULL && picture->bytes != NULL && picture->size <= size - IMAGE_HEADER) {
                    memcpy(image + IMAGE_HEADER, picture->bytes, picture->size);
                }
            }
        }
        image += size;
    }
}
