/*
 * The model files that the bundled mods ship whole (assets/mods/<mod>/files), put through
 * the port's own readers and converters as the game loads them: .mld (texture_data.c and
 * model_data.c, and before them map_objects.c for a room's, in field/), .mlk and .sml with
 * their members (battle_files.c, then the first two), and .sst with its command buffers. A
 * file that one of them refuses, stops at or warns about fails here and is named. The game
 * finds a picture by its name over every file it has loaded, so two files may only use a name
 * for the same picture; and it goes through a battle stage's .sml and .sst side by side, so
 * they are a pair.
 * Names count whatever their case, as the port takes them. Files that are only a patch or a
 * source (.patch, .from) are not looked at.
 *
 * Then a list of a room's model is moved out of its file, in memory: model_data.c has to stop
 * with its message, and not to read there.
 *
 *     cmake --build --preset units-only --target mod_models_tests
 *     build/units-only/mod_models_tests [another mods folder]
 */

#include "platform.h"
#include "../../src/game/include/battle_files.h"
#include "../../src/game/include/model_data.h"
#include "../../src/game/include/texture_data.h"

#include "map_objects.h"
#include "scripting.h"

#include <setjmp.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ENTRY_SIZE 0x2Cu /* of the texture table */
#define MAX_PICTURES 4096
#define MAX_STAGES 256
#define NAME_LENGTH 200

typedef struct Picture {
    char name[33], file[NAME_LENGTH];
    const uint8_t *image;
    uint32_t size;
} Picture;

/* One of a battle stage's two files. */
typedef struct Stage {
    char name[NAME_LENGTH]; /* in small letters, without its ending */
    int commands;           /* it is the .sst */
    int entries;
} Stage;

static Picture pictures[MAX_PICTURES];
static Stage stages[MAX_STAGES];
static int picture_count, failures, warnings, quiet;
static int fields, effects, stage_count;
static const char *root;
static char current[NAME_LENGTH];
static jmp_buf stop;

static void fail(const char *format, ...) {
    va_list args;
    failures++;
    printf("FAIL %s: ", current);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

void skies_log(SkiesLogLevel level, const char *module, const char *format, ...) {
    va_list args;
    if (level < SKIES_LOG_WARNING || quiet) {
        return;
    }
    warnings++;
    printf("%s: %s: ", current, module);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");
}

/* The converters end the game at a fault. Here they end the file. */
void skies_exit(int status) { longjmp(stop, status != 0 ? status : 1); }

/* A block as the game's arena gives one. None is freed: the converters remember the
 * blocks they have done by their address. */
static uint8_t *block(const uint8_t *from, size_t size) {
    uint8_t *memory = calloc(size + 64, 1);
    if (memory == NULL) {
        printf("FAIL: out of memory\n");
        exit(1);
    }
    memory += (32 - ((uintptr_t)memory & 31)) & 31;
    memcpy(memory, from, size);
    return memory;
}

static uint32_t host32(const uint8_t *p) {
    uint32_t value;
    memcpy(&value, p, sizeof(value));
    return value;
}

/* A word of a file as it lies on the disc; 0 past its end. */
static uint32_t disc32(const uint8_t *data, uint32_t size, uint32_t at) {
    if (at > size - 4) {
        return 0;
    }
    return (uint32_t)data[at] << 24 | (uint32_t)data[at + 1] << 16 | (uint32_t)data[at + 2] << 8 | data[at + 3];
}

/* Copies up to size - 1 characters in small letters. */
static void small_letters(char *to, const char *from, size_t size) {
    for (; size > 1 && *from != 0; size--, from++) {
        *to++ = (char)(*from >= 'A' && *from <= 'Z' ? *from + 32 : *from);
    }
    *to = 0;
}

static void picture(const uint8_t *name, const uint8_t *image, uint32_t size) {
    Picture *p;
    int i;
    char lower[33];
    small_letters(lower, (const char *)name, sizeof(lower));
    for (i = 0; i < picture_count; i++) {
        p = &pictures[i];
        if (strcmp(p->name, lower) != 0) {
            continue;
        }
        /* Files may share a picture, if it is the same one: the game keeps the first it loads of a name
         * and counts who uses it (texture_cache_register_archive_texture). */
        if (p->size != size || memcmp(p->image, image, size) != 0) {
            fail("a picture named %s, and %s has another of that name", lower, p->file);
        }
        return;
    }
    if (picture_count == MAX_PICTURES) {
        fail("more pictures than this test keeps");
        return;
    }
    p = &pictures[picture_count++];
    memcpy(p->name, lower, sizeof(lower));
    snprintf(p->file, sizeof(p->file), "%s", current);
    p->image = block(image, size); /* as the file has it: the converter turns its header round */
    p->size = size;
}

/* A model file, as model_load_register_textures loads one: its textures, then the rest. */
static void model(const uint8_t *data, uint32_t size) {
    uint8_t *file = block(data, size);
    uint32_t table, count, at, i;
    if (size < 0x18) {
        fail("a model file of %u bytes", size);
        return;
    }
    skies_texture_archive_to_host(file, size);
    table = host32(file + 0x10);
    count = host32(file + table);
    at = table + 4 + count * ENTRY_SIZE;
    while (count != 0 && at < size && file[at] == 0) { /* texture_cache_register_archive_texture */
        at++;
    }
    for (i = 0; i < count; i++) {
        const uint8_t *entry = file + table + 4 + i * ENTRY_SIZE;
        uint32_t length = host32(entry + 0x28);
        if (length < 0x20 || at > size || length > size - at) {
            fail("picture %u of %u is not inside the file", i, count);
            return;
        }
        picture(entry, file + at, length);
        skies_texture_image_to_host(file + at);
        at += length;
    }
    if (skies_model_file_to_host(file, size) != 1) {
        fail("model_data.c does not convert it");
    }
}

/* A room, with its first model's vertex list (list 0) or polygon list (1) out of the file. */
static void damaged_room(const uint8_t *data, uint32_t size, uint32_t list) {
    uint8_t *file = block(data, size);
    uint32_t models = disc32(data, size, disc32(data, size, 4) + 0x14); /* the first record's */
    uint32_t reference = disc32(data, size, models + 4);
    uint32_t root_node = reference + disc32(data, size, reference) + 8; /* a model's offsets count from here */
    uint32_t child = disc32(data, size, root_node + 0x2C);
    uint32_t chunks = disc32(data, size, root_node + child + 4);
    uint32_t at = root_node + chunks + 4 * list;
    if (child == 0 || chunks == 0 || at > size - 4) {
        fail("its first model is no root with a child that draws, as room.py writes one");
        return;
    }
    memcpy(file + at, "\x7F\xFF\xFF\xF0", 4);
    quiet = 1; /* the message is what is wanted */
    if (setjmp(stop) == 0) {
        skies_texture_archive_to_host(file, size);
        skies_model_file_to_host(file, size);
        fail("model_data.c takes it with a %s list that lies outside it", list == 0 ? "vertex" : "polygon");
    }
    quiet = 0;
}

/* A .mlk, or one of a stage's two files. */
static void archive(const uint8_t *data, uint32_t size, Stage *stage) {
    uint8_t *file = block(data, size);
    int16_t count;
    int i;
    if (skies_battle_archive_to_host(file, size) != 1) {
        fail("battle_files.c does not convert it");
        return;
    }
    memcpy(&count, file + 4, sizeof(count));
    if (count <= 0 || 8u + 16u * (uint32_t)count > size) {
        fail("%d entries in %u bytes", count, size);
        return;
    }
    if (stage != NULL) {
        stage->entries = count;
        if (disc32(data, size, 0) != 0xFFFFFFFFu ||
            disc32(data, size, 4) != ((uint32_t)count << 16 | 0xFFFFu)) {
            fail("it does not begin with -1, -1, its %d entries, -1", count);
        }
    }
    for (i = 0; i < count; i++) {
        const uint8_t *entry = file + 8 + 16 * i;
        uint32_t offset = host32(entry + 4), length = host32(entry + 8);
        if (stage != NULL && host32(entry) != (uint32_t)i) {
            fail("entry %d has the key %u", i, host32(entry)); /* the game counts them, and does not look */
        }
        if (offset > size || length > size - offset) {
            fail("entry %d is not inside the file", i);
        } else if (stage == NULL || !stage->commands) {
            model(file + offset, length);
        } else if (skies_battle_stage_commands_to_host(file + offset, length) != 1) {
            fail("entry %d: battle_files.c does not convert its commands", i);
        }
    }
}

/* The game takes the commands for piece n of a stage from entry n of its .sst, without asking
 * whether there is one (battle_stage_load_models_and_buffers). */
static void pair_stages(void) {
    int i, k;
    for (i = 0; i < stage_count; i++) {
        const Stage *models = &stages[i], *commands = NULL;
        if (models->commands) {
            continue;
        }
        for (k = 0; k < stage_count; k++) {
            if (stages[k].commands && strcmp(stages[k].name, models->name) == 0) {
                commands = &stages[k];
            }
        }
        snprintf(current, sizeof(current), "%s.sml", models->name);
        if (commands == NULL) {
            fail("there is no .sst beside it");
        } else if (commands->entries < models->entries) {
            fail("it has %d pieces, and its .sst commands for %d", models->entries, commands->entries);
        }
    }
}

/* The whole file, or NULL. */
static uint8_t *read_file(const char *path, long *length) {
    FILE *file = fopen(path, "rb");
    uint8_t *data = NULL;
    if (file == NULL) {
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) == 0 && (*length = ftell(file)) > 0 && fseek(file, 0, SEEK_SET) == 0) {
        data = malloc((size_t)*length);
        if (data != NULL && fread(data, 1, (size_t)*length, file) != (size_t)*length) {
            free(data);
            data = NULL;
        }
    }
    fclose(file);
    return data;
}

static void visit(void *context, const char *path, const char *relative) {
    char name[NAME_LENGTH];
    const char *inside, *ending;
    Stage *stage = NULL;
    uint8_t *data;
    long length;
    int before = warnings, failed = failures, room;
    static int damaged; /* one room is tried with its lists out of the file */

    (void)context;
    small_letters(name, relative, sizeof(name));
    inside = strchr(name, '/'); /* past the mod's own folder */
    ending = strrchr(name, '.');
    if (inside == NULL || strncmp(inside, "/files/", 7) != 0 || ending == NULL ||
        (strcmp(ending, ".mld") != 0 && strcmp(ending, ".mlk") != 0 && strcmp(ending, ".sml") != 0 &&
         strcmp(ending, ".sst") != 0)) {
        return;
    }
    snprintf(current, sizeof(current), "%s", relative);
    printf("%s\n", current); /* before it is read: a reader that crashes leaves its name */
    room = strcmp(ending, ".mld") == 0 && strncmp(inside, "/files/field/", 13) == 0;
    fields += room;
    effects += strcmp(ending, ".mlk") == 0;
    if (ending[1] == 's') {
        if (stage_count == MAX_STAGES) {
            fail("more stages than this test keeps");
            return;
        }
        stage = &stages[stage_count++];
        stage->commands = strcmp(ending, ".sst") == 0;
        snprintf(stage->name, sizeof(stage->name), "%.*s", (int)(ending - name), name);
    }

    data = read_file(path, &length);
    if (data == NULL) {
        fail("it cannot be read");
        return;
    }
    if (setjmp(stop) != 0) {
        fail("the game would stop here");
    } else if (length >= 4 && memcmp(data, "AKLZ", 4) == 0) {
        fail("it is compressed, and this test reads files as they are");
    } else if (strcmp(ending, ".mld") == 0) {
        SkiesMapObjects objects;
        char error[256];
        if (room && !skies_map_objects_read(data, (size_t)length, &objects, error, sizeof(error))) {
            fail("map_objects.c refuses it: %s", error);
        } else if (room) {
            skies_map_objects_free(&objects);
        }
        model(data, (uint32_t)length);
    } else {
        archive(data, (uint32_t)length, stage);
    }
    if (warnings != before && failures == failed) {
        fail("a converter warns (above)");
    }
    /* A room has a route's name. A file of people and things for a disc town has a longer one (a008bcm.mld). */
    if (room && !damaged && strlen(inside) == strlen("/files/field/a000a.mld") && failures == failed) {
        damaged = 1;
        damaged_room(data, (uint32_t)length, 0);
        damaged_room(data, (uint32_t)length, 1);
    }
    free(data);
}

int main(int argc, char **argv) {
    root = argc > 1 ? argv[1] : SKIES_BUNDLED_MODS;
    setbuf(stdout, NULL);
    skies_script_list_files(root, "", visit, NULL);
    pair_stages();
    /* The pagoda ships a room and the Sky Sanctum an effect: none means a wrong folder. */
    if (fields < 1 || effects < 1) {
        printf("FAIL: %d room files and %d effect files under %s\n", fields, effects, root);
        return 1;
    }
    if (failures == 0) {
        printf("the game's readers take the bundled mods' %d rooms, %d effects and %d stage files, %d pictures\n",
               fields, effects, stage_count, picture_count);
    }
    return failures != 0;
}
