/*
 * Photo mode's hooks for what the game turns toward its camera (src/features/graphics/facing.c,
 * docs/photo-mode.md): the flat pictures of flames, smoke and sparks. A function that hands out
 * the camera's angles or its eye says so, and the running task's draws whose matrix then faces
 * the camera are marked, so that photo mode can turn them toward its own. skies_facing_on is set
 * only while photo mode's one tick is drawn: otherwise each hook is one load and one branch.
 * They change nothing in the game.
 */
#ifndef SKIES_FACING_HOOKS_H
#define SKIES_FACING_HOOKS_H

extern int skies_facing_on;

enum {
    SKIES_FACING_CAMERA = 1, /* the camera's pitch and yaw */
    SKIES_FACING_UPRIGHT = 2, /* its yaw alone */
    SKIES_FACING_EYE = 4, /* where its eye is */
    SKIES_FACING_LYING = 8, /* its pitch and yaw, less a quarter turn: a picture modelled lying flat */
};
void skies_facing_taken(int what);
void skies_facing_turned(int what, const void *matrix); /* ... and the matrix (3x4) turned by it */

/*
 * A particle the game leaves out because it is past the edge of its screen, drawn all the same
 * in photo mode's tick, whose camera may look that way (skies_photo_show_everything,
 * src/features/photo/photo_mode.cpp). Drawing steps the particle's frame and sets its done flag,
 * which a particle left out does not do, so its actor payload is put back as it was.
 */
extern int skies_photo_show_everything;
enum { SKIES_ACTOR_BYTES = 0x270 };
#define SKIES_PHOTO_DRAW_PAST_EDGE(actor, draw)                     \
    do {                                                            \
        if (skies_photo_show_everything) {                          \
            unsigned char kept_[SKIES_ACTOR_BYTES];                 \
            __builtin_memcpy(kept_, (actor), SKIES_ACTOR_BYTES);    \
            draw;                                                   \
            __builtin_memcpy((actor), kept_, SKIES_ACTOR_BYTES);    \
        }                                                           \
    } while (0)

#endif
