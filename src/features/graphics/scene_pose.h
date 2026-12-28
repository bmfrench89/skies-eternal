/* scene_pose.h: true poses for the 2.0 scene (scene_pose.c, the development notes). */
#ifndef SKIES_SCENE_POSE_H
#define SKIES_SCENE_POSE_H

#include "../../game/include/njobject.h"

#include "skies_scene.h"

/* What an animated draw's pose hangs on: its motions, and the numbers that say how far along
 * they are. */
enum { SKIES_POSE_MOTIONS = 4, SKIES_POSE_CLOCKS = 5 };
typedef struct SkiesPoseMoment {
    const void *motion[SKIES_POSE_MOTIONS]; /* NULL where it has none */
    struct {
        float at;
        float length; /* of the motion the frame number `at` counts through; 0 for a weight between two motions */
    } clock[SKIES_POSE_CLOCKS];
    int clocks;
    float step; /* skies_pose_half: the frames from one tick to the next, the fewest of the clocks that moved */
} SkiesPoseMoment;

void skies_pose_tick_begin(unsigned int tick);
void skies_pose_forget(void);

/* Notes how an item is posed in this tick and gives the moment half way from the last one. 1 when there is one: the
 * nodes of its tree that the game moves itself are then half way too, until skies_pose_done. An item smaller on the
 * screen than `small` in the last tick has none. skies_pose_size tells, after the tick's own draw, how large the item
 * was (a part of the picture's height, 0 not known, SKIES_POSE_UNSEEN when all of it was out of sight). */
#define SKIES_POSE_UNSEEN 1e-6f
int skies_pose_half(const SkiesSceneItemDesc *desc, NjObject *tree, const SkiesPoseMoment *now, float small,
                    SkiesPoseMoment *half);
void skies_pose_size(float size);
void skies_pose_done(void);

/* Things that hang on a hand (a sword, an effect on its blade): items of their own, drawn through a matrix the game
 * took from a node of the character. skies_pose_hand notes such a node as it is drawn, in the character's pose
 * (`posed`) and in the tick. skies_pose_held then says whether an item has kept its place on one since the last tick:
 * the item that carries it (0: none), and, when that has a pose (`posed`, on the way out), in `held` the matrix the hand
 * has it at in it. */
void skies_pose_hand(const void *node, unsigned int carrier, const float *carrier_matrix, const float *matrix, int posed);
unsigned int skies_pose_held(const SkiesSceneItemDesc *desc, unsigned int item, const float *matrix, float *held, int *posed);

/* SKIES_SCENE=turns=1 (skies_scene_turned): a node's rotation as its motion gives it, in a pose or in the tick. */
void skies_pose_turned(const void *node, const float *rotation);

/* How many items were drawn, posed, and of the rest why not, since the last call. */
void skies_pose_log(void);

#endif
