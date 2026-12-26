/*
 * What the tests of the mods' new moves and new fighters share: a mod's battle files read and put
 * through the port's own converters, an archive's models and cameras with their frames, and the
 * fields and keys of scenes and records. Nothing here needs the disc.
 */

#ifndef SKIES_TESTS_BATTLE_PARTS_H
#define SKIES_TESTS_BATTLE_PARTS_H

#include "effect_script.h"
#include "tables.h"

#include <setjmp.h>
#include <stddef.h>
#include <stdint.h>

#define FIRST_FREE_ID 5000000 /* model ids no disc file has (docs/modding/models.md) */
#define LAST_FREE_ID 5099999
#define PICTURE_NAME 33
#define PICTURE_ENTRY 0x2Cu /* the size of an entry in a model file's table of pictures */
#define HIT_SLOT 2 /* what battle_command_params_apply_to_actor takes for a target */

enum { MAX_MEMBERS = 128, MAX_PICTURES = 512, MOTIONS = 2 };

/* A file of an archive. */
typedef struct Member {
    int id;
    int frames[MOTIONS]; /* of its first motions, 0 for none; a camera's two are the eye's and the target's */
    int named;           /* by a command of a scene */
} Member;

typedef struct Archive {
    int member_count, picture_count;
    Member members[MAX_MEMBERS];
    char pictures[MAX_PICTURES][PICTURE_NAME];
    uint64_t sums[MAX_PICTURES]; /* of what each picture holds */
} Archive;

extern char current[200]; /* what a message is about */
extern int failures, warnings, quiet;
extern char reported[600]; /* the last thing the scripts' loaders reported */
extern jmp_buf stop;       /* where to go on when the game would stop */

void fail(const char *format, ...);

/* For skies_script_set_reporter: what the loaders of the tables and the scenes say is wrong. */
void report(int level, const char *message);

/* The whole file with a 0 after it, or NULL. */
uint8_t *read_file(const char *path, size_t *length);

/* A block as the game's arena gives one. None is freed: the converters remember the blocks they
 * have done by their address. */
uint8_t *block(const uint8_t *from, size_t size);

uint32_t host32(const uint8_t *p);

/* A word of a file as it lies on the disc; 0 past its end. */
uint32_t disc32(const uint8_t *data, uint32_t size, uint32_t at);

/* The frames of motion `k` of a model file's first record; 0 when it has none. */
int motion_frames(const uint8_t *data, uint32_t size, uint32_t k);

/* A model file through the converters, as model_load_register_textures and the loader take it;
 * its pictures' names are kept in `archive`. */
void convert_member(Archive *archive, const uint8_t *data, uint32_t size);

/* The archive at `path`, whose header names `kind` and `sub`, into `archive`; `who` for messages. */
void read_archive(Archive *archive, const char *path, const char *who, int kind, int sub);

Member *member_of(Archive *archive, int id);

/* That no model id is in both, and a picture's name only for the same picture: the battle finds both over
 * all it has loaded, and shares a picture it has already (texture_cache_register_archive_texture). */
void check_archives_apart(const Archive *a, const Archive *b);

/* Command `i` of a scene file against the archive: the model it names, if it names one, is there and
 * lasts as long as the command shows it. */
void check_models(Archive *archive, const SkiesEffectFile *file, int i);

const SkiesEffectType *type_of(const SkiesEffectItem *item);

/* A field of a command or record; 0 when its type has none of that name. */
double field(const SkiesEffectItem *item, const char *name);

/* What the battle finds an item by: a scene's kind and move, a record's action and value. */
void key_of(const SkiesEffectFile *file, int i, int *kind, int *sub);
int has_key(const SkiesEffectFile *file, int i, int kind, int sub);

/* The disc's tables, all zeros: the port's own records come after the disc's. */
extern const SkiesTablesSource made_up_disc;

#endif
