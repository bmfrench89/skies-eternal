/*
 * Gilder's smoking victory pose (--dreamcast-victory-pose, docs/restorations.md).
 *
 * When a battle ends with Gilder or an ally hurt, the Dreamcast's Gilder takes a cigar from his
 * mouth and breathes out smoke. Legends gave him a pose with his parrot in its place. The
 * Japanese Dreamcast discs have what is missing (the US ones already have the parrot); --import-dreamcast-textures copies the three
 * files it is in to pose/ in the textures' folder, as they are on the disc. At startup this
 * makes the pose's three files from them and the GameCube disc's own (pose_files.h) and puts
 * them on the disc under names of their own, beside the disc's, which stay as they are.
 *
 * Both poses stay in the game: as each battle is set up a coin is tossed, and for that battle
 * the three names mean the one set or the other (loader.c asks for each file it opens). All
 * three go together, for everyone: the first of the party to strike a pose loads pcwin.mlk for
 * all of them, and the made one differs only in the two members Gilder's pose uses.
 *
 * The toss is the port's own, never the game's random chain, so a battle plays the same with
 * the option on and off.
 *
 * With a mod's version of any of the three files, or files that aren't as expected, the pose is
 * left out and the log says so.
 */

#include "../savestate/save_state.h"
#include "smoking_pose.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL_timer.h>

#include <dolphin/dvd.h>

#include "../../game/include/battle_files.h"
#include "../../host/platform.h"
#include "pose_files.h"

#define MODULE "skies::restorations"

typedef struct MemoryFile {
    const SkiesPoseFile *file;
    size_t at;
} MemoryFile;

/* On the GameCube disc, in the import's folder, and as the made one is put on the disc. */
static const char *const disc_names[SKIES_POSE_FILES] = {"/beff/pcwin.mlk", "/bchara/ma005.std", "/bchara/ma0050.std"};
static const char *const kept_names[SKIES_POSE_FILES] = {"pcwin.mlk", "ma005.std", "ma0050.std"};
static const char *const made_names[SKIES_POSE_FILES] = {"/beff/pcwin_dc.mlk", "/bchara/ma005_dc.std",
                                                         "/bchara/ma0050_dc.std"};
static const char smoke_name[] = "/beff/pcp04.mlk";

static int enabled;
static int forced = -1; /* --victory-pose: 1 the cigar, 0 the parrot, always */
static char textures_folder[1024];
static SkiesPoseFile made[SKIES_POSE_FILES];
static int ready;  /* the made files are on the disc */
static int chosen; /* this battle has the cigar */
static uint64_t chain;

void skies_smoking_pose_enable(int on, const char *folder) {
    enabled = on;
    if (on && folder != NULL) {
        snprintf(textures_folder, sizeof(textures_folder), "%s", folder);
    }
}

int skies_smoking_pose_ready(void) { return ready; }

int skies_smoking_pose_force(const char *pose) {
    if (strcmp(pose, "cigar") != 0 && strcmp(pose, "parrot") != 0) {
        return 0;
    }
    forced = strcmp(pose, "cigar") == 0;
    return 1;
}

static int same_name(const char *a, const char *b) {
    a += *a == '/';
    b += *b == '/';
    for (; *a != 0 && *b != 0; a++, b++) {
        const int x = *a >= 'A' && *a <= 'Z' ? *a + 32 : *a, y = *b >= 'A' && *b <= 'Z' ? *b + 32 : *b;

        if (x != y) {
            return 0;
        }
    }
    return *a == *b;
}

int skies_smoking_pose_uses(const char *disc_path) {
    int i;

    for (i = 0; i < SKIES_POSE_FILES; i++) {
        if (same_name(disc_path, disc_names[i])) {
            return enabled;
        }
    }
    return 0;
}

/* ---- The made files, for the DVD overlay ---- */

static void *memory_open(void *source) {
    MemoryFile *handle = calloc(1, sizeof(*handle));

    if (handle != NULL) {
        handle->file = source;
    }
    return handle;
}

static void memory_close(void *handle) { free(handle); }

static int64_t memory_read(void *opened, uint8_t *buffer, size_t length) {
    MemoryFile *handle = opened;
    const size_t left = handle->file->size - handle->at;

    if (length > left) {
        length = left;
    }
    memcpy(buffer, handle->file->data + handle->at, length);
    handle->at += length;
    return (int64_t)length;
}

static int64_t memory_seek(void *opened, int64_t offset, int32_t whence) {
    MemoryFile *handle = opened;
    const int64_t at =
        offset + (whence == SEEK_SET ? 0 : (int64_t)(whence == SEEK_CUR ? handle->at : handle->file->size));

    if (at < 0 || (uint64_t)at > handle->file->size) {
        return -1;
    }
    handle->at = (size_t)at;
    return at;
}

static const SkiesOverlaySource memory_file = {memory_open, memory_close, memory_read, memory_seek};

static SkiesPoseFile disc_file(const char *name) {
    SkiesPoseFile file = {NULL, 0};
    const int entry = DVDConvertPathToEntrynum(name);

    if (entry >= 0) {
        file.data = skies_disc_read_whole(entry, &file.size);
    }
    return file;
}

static SkiesPoseFile kept_file(const char *name) {
    SkiesPoseFile file = {NULL, 0};
    char path[1100];
    FILE *in;
    long size;

    snprintf(path, sizeof(path), "%s/pose/%s", textures_folder, name);
    in = fopen(path, "rb");
    if (in == NULL) {
        return file;
    }
    if (fseek(in, 0, SEEK_END) == 0 && (size = ftell(in)) > 0 && size < 0x1000000 && fseek(in, 0, SEEK_SET) == 0) {
        file.data = malloc((size_t)size);
        if (file.data != NULL && fread(file.data, 1, (size_t)size, in) == (size_t)size) {
            file.size = (size_t)size;
        }
    }
    fclose(in);
    return file;
}

void skies_smoking_pose_files(int replaced, SkiesLanguageFileVisitor visit, void *context) {
    SkiesPoseSource source = {0};
    const char *problem = NULL;
    int i, missing = 0;

    if (!enabled) {
        return;
    }
    if (replaced) {
        skies_log(SKIES_LOG_WARNING, MODULE,
                  "--dreamcast-victory-pose: a mod has its own version of a file the pose is in, so it is left out");
        return;
    }
    for (i = 0; i < SKIES_POSE_FILES; i++) {
        source.dreamcast[i] = kept_file(kept_names[i]);
        missing += source.dreamcast[i].size == 0;
    }
    if (missing != 0) {
        skies_log(SKIES_LOG_WARNING, MODULE,
                  "--dreamcast-victory-pose: no pose in \"%s\" (it takes the Japanese Dreamcast discs: import them again for it)",
                  textures_folder);
    } else {
        for (i = 0; i < SKIES_POSE_FILES; i++) {
            source.gamecube[i] = disc_file(disc_names[i]);
        }
        source.smoke = disc_file(smoke_name);
        source.command_fields = skies_battle_command_fields;
        if (skies_pose_build(&source, made, &problem)) {
            for (i = 0; i < SKIES_POSE_FILES; i++) {
                visit(context, made_names[i], made[i].size, &memory_file, &made[i]);
            }
            ready = 1;
            chain = SDL_GetTicksNS() ^ SDL_GetPerformanceCounter();
            skies_log(SKIES_LOG_INFO, MODULE, "--dreamcast-victory-pose: Gilder's smoking victory pose is aboard");
        } else {
            skies_log(SKIES_LOG_WARNING, MODULE, "--dreamcast-victory-pose: %s isn't as expected, so the pose is left out",
                      problem);
        }
    }
    for (i = 0; i < SKIES_POSE_FILES; i++) {
        free(source.gamecube[i].data);
        free(source.dreamcast[i].data);
    }
    free(source.smoke.data);
}

/* ---- In the game ---- */

void skies_smoking_pose_battle(void) {
    uint64_t value;

    if (!ready || !enabled) {
        chosen = 0;
        return;
    }
    if (forced >= 0) {
        chosen = forced;
    } else { /* splitmix64 */
        value = chain += 0x9E3779B97F4A7C15u;
        value = (value ^ value >> 30) * 0xBF58476D1CE4E5B9u;
        value = (value ^ value >> 27) * 0x94D049BB133111EBu;
        chosen = (int)((value ^ value >> 31) >> 63);
    }
    skies_log(SKIES_LOG_INFO, MODULE, "Gilder's victory pose when someone is hurt, this battle: %s",
              chosen ? "the cigar" : "the parrot");
}

const char *skies_smoking_pose_path(const char *path) {
    int i;

    for (i = 0; ready && chosen && i < SKIES_POSE_FILES; i++) {
        if (same_name(path, disc_names[i])) {
            return made_names[i];
        }
    }
    return path;
}

/* Save states (src/features/savestate): this battle's pose. */
void skies_state_smoking_pose(SkiesState *state) {
    SKIES_STATE_VALUE(state, chosen);
    SKIES_STATE_VALUE(state, chain);
}
