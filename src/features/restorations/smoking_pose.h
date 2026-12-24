/*
 * Gilder's smoking victory pose (smoking_pose.c), where the DVD overlay takes its files. The
 * flags and the game's side are in src/host/platform.h.
 */
#ifndef SKIES_SMOKING_POSE_H
#define SKIES_SMOKING_POSE_H

#include "../language/disc_source.h"

/* Whether `disc_path` is a disc file the pose is made from, and the pose is wanted. */
int skies_smoking_pose_uses(const char *disc_path);

/* The made files, for the DVD overlay (mod_files.c), before it is set up: they read the disc's
 * own. None when the pose is off or `replaced` says that a mod has one of the disc's. */
void skies_smoking_pose_files(int replaced, SkiesLanguageFileVisitor visit, void *context);

#endif
