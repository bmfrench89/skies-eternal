/*
 * The files of Gilder's smoking victory pose, made from both games' (docs/restorations.md).
 *
 * Nothing here touches the game or a disc: it takes the files' bytes, so the tests run it on
 * made-up ones (tests/formats/pose_files_tests.c).
 */
#ifndef SKIES_POSE_FILES_H
#define SKIES_POSE_FILES_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SkiesPoseFile {
    uint8_t *data;
    size_t size;
} SkiesPoseFile;

/* The three files the pose lives in. */
enum { SKIES_POSE_ARCHIVE, SKIES_POSE_RECORDS, SKIES_POSE_SCENES, SKIES_POSE_FILES };

typedef struct SkiesPoseSource {
    SkiesPoseFile gamecube[SKIES_POSE_FILES];  /* unpacked, as on the GameCube disc */
    SkiesPoseFile dreamcast[SKIES_POSE_FILES]; /* as on the Dreamcast disc, little-endian */
    SkiesPoseFile smoke; /* a GameCube archive with the smoke sprite (beff/pcp04.mlk), unpacked */
    /* A battle command's fields, as disc_layout.h writes them, or NULL
     * (skies_battle_command_fields). */
    const char *(*command_fields)(int kind, int id);
} SkiesPoseSource;

/* Makes the three files, the caller's to free. Returns 0 and makes none when a file is not what
 * this knows, with the reason in `problem`. */
int skies_pose_build(const SkiesPoseSource *source, SkiesPoseFile out[SKIES_POSE_FILES], const char **problem);

/* Whether a Dreamcast disc's ma0050.std has the smoking pose. The Japanese disc's does; the US
 * one's already has the parrot. */
int skies_pose_smokes(SkiesPoseFile dreamcast_scenes);

/* The steps, for the tests. Each returns a new file, or one without data. */

/* The archive with members' data replaced; keys[i] gets with[i]. */
SkiesPoseFile skies_pose_archive_with(SkiesPoseFile archive, const uint32_t *keys, const SkiesPoseFile *with,
                                      int count);
/* The GameCube's motion file with the Dreamcast's motion: the model, its names and its texture
 * stay the GameCube's. */
SkiesPoseFile skies_pose_motion(SkiesPoseFile gamecube, SkiesPoseFile dreamcast);
/* The GameCube's file of a one-node model with the Dreamcast's mesh; its textures stay. */
SkiesPoseFile skies_pose_mesh(SkiesPoseFile gamecube, SkiesPoseFile dreamcast);
/* The GameCube's scene table with the commands of `scene` replaced by the Dreamcast's. */
SkiesPoseFile skies_pose_scenes(SkiesPoseFile gamecube, SkiesPoseFile dreamcast, int scene,
                                const char *(*command_fields)(int kind, int id));
/* The GameCube's motion records with the blend of `scene`'s from the Dreamcast. */
SkiesPoseFile skies_pose_records(SkiesPoseFile gamecube, SkiesPoseFile dreamcast, int scene);

#ifdef __cplusplus
}
#endif

#endif
