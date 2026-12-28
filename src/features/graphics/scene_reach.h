/* scene_reach.h: how far an animated thing can go from where it is drawn (scene_reach.c, the development notes). */
#ifndef SKIES_SCENE_REACH_H
#define SKIES_SCENE_REACH_H

#include "../../game/include/njobject.h"

#include "scene_pose.h"

/* The furthest any vertex of `tree` can lie from the origin it is drawn at, in the tree's own units, wherever its
 * motions have it at `moment`; -1 when that can't be told. `tick` numbers the ticks: what was read of a motion is
 * read again after a second. */
float skies_scene_tree_reach(const NjObject *tree, const SkiesPoseMoment *moment, unsigned int tick);

/* Whether a motion carries what it moves along, so that it does not end where it starts. */
int skies_scene_motion_travels(const void *file);

/* The furthest vertex of a model from its node (scene.c); -1 when its list can't be read. */
float skies_scene_model_reach(const NjChunkModel *model);

#endif
